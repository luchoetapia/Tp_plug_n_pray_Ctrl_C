#include "planificador/planificador.h"

// Largo plazo
t_queue* cola_new;
pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;

// Corto plazo
t_queue* cola_exec;
t_queue* cola_block;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block = PTHREAD_MUTEX_INITIALIZER;

int tiempo_quantum;

// Flag de compactacion en curso: bloquea agregar_a_ready y ready_a_exec
static _Atomic bool compactando = false;


// Mediano plazo
t_queue* cola_block_susp;
t_queue* cola_block_ready;
pthread_mutex_t mutex_block_susp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_mediano_plazo = PTHREAD_MUTEX_INITIALIZER;

// Colas de READY
t_list* colas_ready;
t_list* algoritmos_colas;

// Procesos esperando memoria (MEM_ALLOC sin espacio). mutex_reintento_alloc
// serializa los reintentos para no pedir dos veces el mismo segmento.
t_list* esperando_memoria;
pthread_mutex_t mutex_esperando_memoria = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_reintento_alloc = PTHREAD_MUTEX_INITIALIZER;

void iniciar_colas_planificador() {
    cola_new = queue_create();
    cola_exec = queue_create();
    cola_block = queue_create();
    cola_block_susp = queue_create();
    cola_block_ready = queue_create();
    esperando_memoria = list_create();

    tiempo_quantum = obtener_quantum();

    iniciar_colas_ready();
    iniciar_lista_pcb();

    logear_info("Se inicializaron las colas de estados en el planificador");
}

uint32_t nuevo_proceso(char* path, uint32_t prioridad) {
    pthread_mutex_lock(&mutex_new);
    t_pcb* pcb = crear_pcb(path, prioridad);
    uint32_t pid = pcb -> pid;

    // agregar a new
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    logear_info("Se agrego a la cola NEW el proceso %d", pcb -> pid);
    return pid;
}

// PLANIFICADOR - LARGO PLAZO
void new_a_ready() {
    pthread_mutex_lock(&mutex_new);

    while (!queue_is_empty(cola_new)) {
        t_pcb* pcb = queue_pop(cola_new);

        bool se_puede_crear = solicitar_creacion_a_ker_mem(pcb -> pid, pcb -> path);

        if (se_puede_crear) {
            pcb = cambiar_estado_pcb(pcb, READY);
            agregar_a_ready(pcb);
        }

        else {
            logear_info("No se pudo pasar el proceso %d a READY", pcb -> pid);

            // Se vuelve a guardar en new al principio de la cola   
            list_add_in_index(cola_new->elements, 0, pcb);

            break;
        };
    }
    pthread_mutex_unlock(&mutex_new);
}

void exec_a_exit(uint32_t pid, char* motivo) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    if (pcb == NULL) {
        logear_error("EXIT: el proceso %u no se encontro en EXEC", pid);
        notificar_fin_proceso(pid);
        return;
    }

    pcb = cambiar_estado_pcb(pcb, EXIT);
    logear_info("## (%u) finalizó su ejecución con motivo de %s", pid, motivo);
    notificar_fin_proceso(pid);

    // Se saca de la lista global de PCBs antes de liberarlo para no dejar un
    // puntero colgante que obtener_por_pid pueda devolver (use-after-free).
    pthread_mutex_lock(&mutex_lista_pcb);
    list_remove_by_condition(lista_pcb, es_pid_buscado);
    pthread_mutex_unlock(&mutex_lista_pcb);

    free(pcb);
}

// BSOD
void bsod() {
    logear_error("## Memoria corrupta - Blue Screen of Death (BSOD)");

    pthread_mutex_lock(&mutex_lista_pcb);
    t_list* pcbs = list_duplicate(lista_pcb);
    pthread_mutex_unlock(&mutex_lista_pcb);

    for (int i = 0; i < list_size(pcbs); i++) {
        t_pcb* pcb = list_get(pcbs, i);

        if (pcb -> estado != EXIT) cambiar_estado_pcb(pcb, EXIT);

        logear_info("## (%u) finalizó su ejecución con motivo de BSOD", pcb -> pid);
        notificar_fin_proceso(pcb -> pid);
    }

    list_destroy(pcbs);

    logear_error("## Kernel Scheduler finalizado por BSOD");
    finalizar_logger();
    exit(EXIT_FAILURE);
}

// PLANIFICADOR - CORTO PLAZO (Grado de multiprogramacion)
int obtener_quantum() {
    if (!config_has_property(config_scheduler, "RR_QUANTUM")) {
        logear_error("No se encontro el quantum en config");
        return 0;
    }

    return config_get_int_value(config_scheduler, "RR_QUANTUM");
}

void ready_a_exec() {
    if (compactando) {
        logear_info("Compactacion en curso, no se despacha a exec");
        return;
    }

    if (!hay_cpu_disponible()) {
        logear_info("No hay CPU disponible actualmente");
        return;
    }

    t_exec_data* data = seleccionar_pcb_ready();
    t_pcb* pcb = data -> pcb;
    char* algoritmo = data -> algoritmo;
    free(data);

    if (pcb == NULL) {
        // No hay procesos en READY para planificar
        return;
    }

    (pcb -> rafaga)++;
    enviar_proceso_a_cpu(pcb -> pid);
    pcb = cambiar_estado_pcb(pcb, EXEC);

    pthread_mutex_lock(&mutex_exec);
    queue_push(cola_exec, pcb);
    pthread_mutex_unlock(&mutex_exec);

    // Solo RR desaloja por quantum; FIFO ejecuta hasta bloquearse o terminar.
    if (algoritmo != NULL && strcmp(algoritmo, "RR") == 0) {
        pthread_t hilo;
        pthread_create(&hilo, NULL, calcular_quantum, pcb);
        pthread_detach(hilo);
    }
}

void exec_a_block(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    if (pcb == NULL) {
        return;
    }

    pcb = cambiar_estado_pcb(pcb, BLOCK);

    pthread_mutex_lock(&mutex_block);
    queue_push(cola_block, pcb);
    pthread_mutex_unlock(&mutex_block);

    // Mediano plazo: arranca el conteo para una suspension.
    iniciar_timer_suspension(pcb);
}

void block_a_ready(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_block);
    t_pcb* pcb = list_remove_by_condition(cola_block->elements, es_pid_buscado);

    if (pcb != NULL) {
        pthread_mutex_unlock(&mutex_block);

        pcb = cambiar_estado_pcb(pcb, READY);
        logear_info("## (%u) finalizó IO y pasa a READY", pid);
        agregar_a_ready(pcb);
        ready_a_exec();
        return;
    }

    // No estaba en BLOCK: el timer ya lo movio a SUSP. BLOCK. Sigue protegido por
    // mutex_block porque el timer mantiene ese lock durante toda la transicion.
    pthread_mutex_lock(&mutex_block_susp);
    pcb = list_remove_by_condition(cola_block_susp->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_block_susp);
    pthread_mutex_unlock(&mutex_block);

    if (pcb == NULL) {
        logear_error("Fin de IO: no se encontro el proceso %u en BLOCK ni en SUSP. BLOCK", pid);
        return;
    }

    pcb = cambiar_estado_pcb(pcb, BLOCK_READY);
    logear_info("## (%u) finalizó IO y pasa a SUSP. READY", pid);

    pthread_mutex_lock(&mutex_block_ready);
    queue_push(cola_block_ready, pcb);
    pthread_mutex_unlock(&mutex_block_ready);

    intentar_dessuspension();
}

// Vuelca el STDIN pendiente (si lo hay) en memoria. Debe llamarse con el
// proceso YA en memoria principal (des-suspendido) y ANTES de pasarlo a READY.
void flush_stdin_pendiente(t_pcb* pcb) {
    if (pcb->stdin_pendiente == NULL) return;

    t_stdin_pendiente* p = pcb->stdin_pendiente;
    pcb->stdin_pendiente = NULL;

    escribir_input_io(pcb->pid, p->size, p->direccion_logica, p->msg);

    free(p->msg);
    free(p);
}

// Fin de IO STDIN: el input SOLO puede escribirse con el proceso en memoria
// principal. Si no se suspendio, se escribe ya. Si venia suspendido, el write
// queda pendiente en el PCB y se vuelca en intentar_dessuspension(), recien
// cuando los segmentos vuelven de SWAP y siempre antes de pasar a READY.
// Toma posesion de msg.
void fin_io_stdin(uint32_t pid, int size, uint32_t direccion_logica, char* msg) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_block);
    t_pcb* pcb = list_remove_by_condition(cola_block->elements, es_pid_buscado);

    if (pcb != NULL) {
        // No se suspendio: sus segmentos siguen en memoria, escribimos ahora.
        pthread_mutex_unlock(&mutex_block);

        escribir_input_io(pid, size, direccion_logica, msg);
        free(msg);

        pcb = cambiar_estado_pcb(pcb, READY);
        logear_info("## (%u) finalizó IO y pasa a READY", pid);
        agregar_a_ready(pcb);
        ready_a_exec();
        return;
    }

    // El timer ya lo movio a SUSP. BLOCK (protegido por mutex_block, que el
    // timer sostiene durante toda la transicion).
    pthread_mutex_lock(&mutex_block_susp);
    pcb = list_remove_by_condition(cola_block_susp->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_block_susp);
    pthread_mutex_unlock(&mutex_block);

    if (pcb == NULL) {
        logear_error("Fin de IO STDIN: no se encontro el proceso %u en BLOCK ni en SUSP. BLOCK", pid);
        free(msg);
        return;
    }

    // Dejamos el write pendiente: se escribe al des-suspender, antes de READY.
    pcb->stdin_pendiente = malloc(sizeof(t_stdin_pendiente));
    pcb->stdin_pendiente->size = size;
    pcb->stdin_pendiente->direccion_logica = direccion_logica;
    pcb->stdin_pendiente->msg = msg;

    pcb = cambiar_estado_pcb(pcb, BLOCK_READY);
    logear_info("## (%u) finalizó IO y pasa a SUSP. READY", pid);

    pthread_mutex_lock(&mutex_block_ready);
    queue_push(cola_block_ready, pcb);
    pthread_mutex_unlock(&mutex_block_ready);

    intentar_dessuspension();
}

// EXEC -> BLOCK por falta de memoria. No arranca timer de suspension (no tiene
// segmentos que mover a SWAP); espera a que se libere memoria para reintentar.
void bloquear_por_falta_memoria(uint32_t pid, uint32_t id_segmento, int size) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    if (pcb == NULL)
        return;

    cambiar_estado_pcb(pcb, BLOCK);
    logear_info("## (%u) Sin memoria para el segmento %u - Bloqueado esperando memoria", pid, id_segmento);

    t_alloc_pendiente* pendiente = malloc(sizeof(t_alloc_pendiente));
    pendiente->pcb = pcb;
    pendiente->id_segmento = id_segmento;
    pendiente->size = size;

    pthread_mutex_lock(&mutex_esperando_memoria);
    list_add(esperando_memoria, pendiente);
    pthread_mutex_unlock(&mutex_esperando_memoria);
}

// Se llama al liberarse memoria (fin de proceso, MEM_FREE, suspension, nuevo
// stick, compactacion). Reintenta el MEM_ALLOC de cada Proceso en espera y, si
// entra, lo pasa a READY para que continue con la instruccion siguiente.
void reintentar_mem_alloc_pendientes() {
    pthread_mutex_lock(&mutex_reintento_alloc);

    pthread_mutex_lock(&mutex_esperando_memoria);
    t_list* pendientes = list_duplicate(esperando_memoria);
    pthread_mutex_unlock(&mutex_esperando_memoria);

    for (int i = 0; i < list_size(pendientes); i++) {
        t_alloc_pendiente* p = list_get(pendientes, i);

        if (!solicitar_mem_alloc(p->pcb->pid, p->id_segmento, p->size))
            continue;

        pthread_mutex_lock(&mutex_esperando_memoria);
        list_remove_element(esperando_memoria, p);
        pthread_mutex_unlock(&mutex_esperando_memoria);

        cambiar_estado_pcb(p->pcb, READY);
        logear_info("## (%u) Obtuvo memoria para el segmento %u y pasa a READY", p->pcb->pid, p->id_segmento);
        agregar_a_ready(p->pcb);
        ready_a_exec();
        free(p);
    }

    list_destroy(pendientes);
    pthread_mutex_unlock(&mutex_reintento_alloc);
}

void exec_a_ready(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    // Pudo finalizar entre el fin de quantum y este punto.
    if (pcb == NULL)
        return;

    pcb = cambiar_estado_pcb(pcb, READY);
    agregar_a_ready(pcb);
}

// PLANIFICADOR - CORTO PLAZO (Colas de READY)

bool es_algoritmo_cmn() {
    char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
    bool resultado = (algoritmo != NULL && strcmp(algoritmo, "CMN") == 0);
    free(algoritmo);
    return resultado;
}

void iniciar_colas_ready() {
    colas_ready = list_create();
    algoritmos_colas = list_create();

    if (es_algoritmo_cmn()) {
        char* raw = get_config("QUEUES_ALGORITHMS");
        if (raw == NULL) {
            logear_error("No se encontro QUEUES_ALGORITHMS en config");
            return;
        }

        char** algoritmos = string_get_string_as_array(raw); // parsea "[FIFO,RR,...]"
        for (int i = 0; algoritmos[i] != NULL; i++) {
            list_add(algoritmos_colas, strdup(algoritmos[i]));
            list_add(colas_ready, queue_create());
        }

        string_array_destroy(algoritmos);
        free(raw);
    }
    else {
        // FIFO / RR: una sola cola que comparte la misma estructura que CMN.
        char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
        list_add(algoritmos_colas, strdup(algoritmo != NULL ? algoritmo : "FIFO"));
        list_add(colas_ready, queue_create());
        free(algoritmo);
    }

    logear_info("Se inicializaron %d colas de READY", list_size(colas_ready));
}

int indice_de_cola(t_pcb* pcb) {
    if (!es_algoritmo_cmn())
        return 0;

    int cantidad_colas = list_size(colas_ready);

    // No se planifican prioridades fuera del rango definido por config
    if (pcb -> prioridad >= (uint32_t) cantidad_colas) {
        logear_error("No se planifica el proceso %d: prioridad %d fuera del rango de colas [0, %d)",
                     pcb -> pid, pcb -> prioridad, cantidad_colas);
        return -1;
    }

    return (int) pcb -> prioridad;
}

void agregar_a_ready(t_pcb* pcb) {
    int indice = indice_de_cola(pcb);
    if (indice < 0)
        return;

    pthread_mutex_lock(&mutex_ready);
    t_queue* cola = list_get(colas_ready, indice);
    queue_push(cola, pcb);
    pthread_mutex_unlock(&mutex_ready);

    // Desalojo por cola mas prioritaria, si esta habilitado por config (solo aplica a CMN)
    intentar_desalojo_por_prioridad(pcb);
}

// Indica si el desalojo entre colas esta habilitado.
bool desalojo_entre_colas_habilitado() {
    char* valor = get_config("QUEUE_PREEMPTION");
    bool resultado = (valor != NULL && strcmp(valor, "TRUE") == 0);
    if (valor != NULL) free(valor);
    return resultado;
}

// Desalojo por cola mas prioritaria
void intentar_desalojo_por_prioridad(t_pcb* nuevo) {
    if (!es_algoritmo_cmn() || !desalojo_entre_colas_habilitado())
        return;

    // Si hay una CPU libre, el proceso nuevo se despachara sin necesidad de desalojar.
    if (hay_cpu_disponible())
        return;

    // Busca el proceso en ejecucion menos prioritario
    pthread_mutex_lock(&mutex_exec);
    t_pcb* menos_prioritario = NULL;
    for (int i = 0; i < list_size(cola_exec->elements); i++) {
        t_pcb* en_exec = list_get(cola_exec->elements, i);
        if (menos_prioritario == NULL || en_exec->prioridad > menos_prioritario->prioridad)
            menos_prioritario = en_exec;
    }

    bool hay_que_desalojar = (menos_prioritario != NULL &&
                              menos_prioritario->prioridad > nuevo->prioridad);
    uint32_t pid_desalojar = hay_que_desalojar ? menos_prioritario->pid : 0;
    uint32_t prioridad_desalojar = hay_que_desalojar ? menos_prioritario->prioridad : 0;
    pthread_mutex_unlock(&mutex_exec);

    if (!hay_que_desalojar)
        return;

    logear_info("## (%u) Prioridad: %u - Desalojado por cola más prioritaria por el proceso %u con prioridad %u",
                pid_desalojar, prioridad_desalojar, nuevo->pid, nuevo->prioridad);

    interrumpir_cpu_de_pid(pid_desalojar);
}

void aplicar_herencia_prioridad(uint32_t pid, uint32_t nueva_prioridad) {
    if (!es_algoritmo_cmn()) {
        cambiar_prioridad(pid, nueva_prioridad);
        return;
    }

    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_ready);

    t_pcb* pcb = NULL;
    int origen = -1;
    for (int i = 0; i < list_size(colas_ready); i++) {
        t_queue* cola = list_get(colas_ready, i);
        pcb = list_remove_by_condition(cola->elements, es_pid_buscado);
        if (pcb != NULL) {
            origen = i;
            break;
        }
    }

    if (pcb != NULL) {
        int indice = indice_de_cola(pcb);

        if (indice < 0)
            indice = origen;
        
        queue_push(list_get(colas_ready, indice), pcb);
    }

    pthread_mutex_unlock(&mutex_ready);
}

t_exec_data* seleccionar_pcb_ready() {
    t_exec_data* data = malloc(sizeof(t_exec_data));
    data->pcb = NULL;
    data->algoritmo = NULL;

    pthread_mutex_lock(&mutex_ready);
    for (int prioridad = 0; prioridad < list_size(colas_ready); prioridad++) {
        t_queue* cola = list_get(colas_ready, prioridad);

        if (!queue_is_empty(cola)) {
            data->pcb = queue_pop(cola);
            data->algoritmo = list_get(algoritmos_colas, prioridad);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    return data;
}

// PLANIFICADOR - MEDIANO PLAZO
int obtener_suspension_timeout() {
    if (!config_has_property(config_scheduler, "SUSPENSION_TIMEOUT")) {
        logear_error("No se encontro SUSPENSION_TIMEOUT en config");
        return 0;
    }

    return config_get_int_value(config_scheduler, "SUSPENSION_TIMEOUT");
}
void iniciar_timer_suspension(t_pcb* pcb) {
    pthread_t hilo;
    pthread_create(&hilo, NULL, rutina_suspension, pcb);
    pthread_detach(hilo);
}

void* rutina_suspension(void* arg) {
    t_pcb* pcb = (t_pcb*) arg;

    int timeout = obtener_suspension_timeout();
    usleep((useconds_t) timeout * 1000);

    pthread_mutex_lock(&mutex_block);

    if (!list_remove_element(cola_block->elements, pcb)) {
        pthread_mutex_unlock(&mutex_block);
        return NULL;
    }

    cambiar_estado_pcb(pcb, BLOCK_SUSP);

    pthread_mutex_lock(&mutex_block_susp);
    queue_push(cola_block_susp, pcb);
    pthread_mutex_unlock(&mutex_block_susp);

    pthread_mutex_unlock(&mutex_block);
    notificar_suspension_a_ker_mem(pcb->pid);

    // La suspension libero memoria principal: puede alcanzar para un pendiente.
    reintentar_mem_alloc_pendientes();
    return NULL;
}

t_pcb* mejor_candidato_dessuspension(t_list* pendientes) {
    t_pcb* mejor = NULL;
    for (int i = 0; i < list_size(pendientes); i++) {
        t_pcb* actual = list_get(pendientes, i);
        if (mejor == NULL || actual->prioridad < mejor->prioridad)
            mejor = actual;
    }
    return mejor;
}

void intentar_dessuspension() {
    pthread_mutex_lock(&mutex_mediano_plazo);

    pthread_mutex_lock(&mutex_block_ready);
    t_list* pendientes = list_duplicate(cola_block_ready->elements);
    pthread_mutex_unlock(&mutex_block_ready);

    while (!list_is_empty(pendientes)) {
        t_pcb* candidato = mejor_candidato_dessuspension(pendientes);
        list_remove_element(pendientes, candidato);

        if (!solicitar_dessuspension_a_ker_mem(candidato->pid))
            continue;

        pthread_mutex_lock(&mutex_block_ready);
        bool removido = list_remove_element(cola_block_ready->elements, candidato);
        pthread_mutex_unlock(&mutex_block_ready);

        if (!removido)
            continue;

        // Segmentos ya en memoria principal: si habia un STDIN pendiente, se
        // escribe AHORA (antes de READY) para que ninguna CPU lea la direccion
        // con el dato viejo.
        flush_stdin_pendiente(candidato);

        cambiar_estado_pcb(candidato, READY);
        agregar_a_ready(candidato);
        ready_a_exec();
    }

    list_destroy(pendientes);
    pthread_mutex_unlock(&mutex_mediano_plazo);
}

// PLANIFICADOR - COMPACTACION
void manejo_compactacion_planificador() {
    compactando = true;

    pthread_mutex_lock(&mutex_exec);
    pthread_mutex_lock(&mutex_ready);

    while (!queue_is_empty(cola_exec)) {
        t_pcb* pcb = cambiar_estado_pcb(queue_pop(cola_exec), READY);
        int indice = indice_de_cola(pcb);

        if (indice < 0)
            continue;
        
        t_queue* cola = list_get(colas_ready, indice);
        list_add_in_index(cola->elements, 0, pcb);
    }

    pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_ready);
}

void fin_compactacion_planificador() {
    compactando = false;
    reintentar_mem_alloc_pendientes();
}

void* calcular_quantum(void* arg) {
    t_pcb* pcb = (t_pcb*) arg;

    // Se copian pid/rafaga porque el pcb puede liberarse durante el usleep.
    uint32_t pid = pcb -> pid;
    int rafaga = pcb -> rafaga;

    usleep(tiempo_quantum * 1000);

    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_lista_pcb);
    t_pcb* vigente = list_find(lista_pcb, es_pid_buscado);
    bool desalojar = (vigente != NULL && vigente->estado == EXEC && vigente->rafaga == rafaga);
    pthread_mutex_unlock(&mutex_lista_pcb);

    // Solo interrumpe; la transicion EXEC->READY la hace el handler de OP_FIN_QUANTUM.
    if (desalojar)
        interrumpir_cpu_de_pid(pid);

    return NULL;
}