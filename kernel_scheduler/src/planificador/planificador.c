#include "planificador/planificador.h"

// Colas y semaforos
// Largo plazo
t_queue* cola_new;
sem_t sem_new;
pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;

// Corto plazo
t_queue* cola_exec;
t_queue* cola_block;
sem_t sem_ready;
sem_t sem_exec;
sem_t sem_block;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block = PTHREAD_MUTEX_INITIALIZER;

// Flag de compactacion en curso: bloquea agregar_a_ready y ready_a_exec
static _Atomic bool compactando = false;

// Mediano plazo
t_queue* cola_block_susp;
t_queue* cola_block_ready;
sem_t sem_block_susp;
sem_t sem_block_ready;
pthread_mutex_t mutex_block_susp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_mediano_plazo = PTHREAD_MUTEX_INITIALIZER;

// Colas de READY
t_list* colas_ready;
t_list* algoritmos_colas;

void iniciar_colas_planificador() {
    cola_new = queue_create();
    cola_exec = queue_create();
    cola_block = queue_create();
    cola_block_susp = queue_create();
    cola_block_ready = queue_create();

    sem_init(&sem_new, 0, 0);
    sem_init(&sem_ready, 0, 0);
    sem_init(&sem_exec, 0, 0);
    sem_init(&sem_block, 0, 0);
    sem_init(&sem_block_susp, 0, 0);
    sem_init(&sem_block_ready, 0, 0);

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

    int quantum = -1;
    t_pcb* pcb = seleccionar_pcb_ready(&quantum);

    if (pcb == NULL) {
        // No hay procesos en READY para planificar
        return;
    }

    enviar_proceso_a_cpu(pcb -> pid, quantum);
    pcb = cambiar_estado_pcb(pcb, EXEC);

    pthread_mutex_lock(&mutex_exec);
    queue_push(cola_exec, pcb);
    pthread_mutex_unlock(&mutex_exec);
}

void exec_a_block(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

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

// Desalojo (fin de quantum): el proceso vuelve de EXEC a READY, reencolandose
// en la cola que corresponde a su prioridad (o en la cola READY unica).
void exec_a_ready(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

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

// Inicializa la lista de colas de READY, unificando ambos algoritmos:
//   - CMN: una cola por cada algoritmo definido en QUEUES_ALGORITHMS,
//          el indice de cada cola representa el nivel de prioridad (0 = mas prioritaria).
//   - FIFO / RR: una unica cola (nivel 0) que usa el algoritmo global de PLANIFICATION_ALGORITHM.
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

// Devuelve el indice de cola que le corresponde al proceso, o -1 si no es planificable.
// En CMN el indice es la prioridad; en FIFO/RR siempre es la cola unica (nivel 0).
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

// Encola el proceso en la cola de READY que le corresponde. Tanto FIFO/RR como
// CMN recorren la misma estructura: solo cambia el indice de cola seleccionado.
void agregar_a_ready(t_pcb* pcb) {
    if (compactando) {
        logear_info("## (%u) Compactacion en curso, proceso no agregado a ready", pcb->pid);
        return;
    }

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

// PLANIFICADOR - HERENCIA DE PRIORIDADES
//
// Efecto de la herencia (o de su restauracion) sobre las colas de planificacion.
// Cambia la prioridad del proceso y, si es CMN y el proceso esta esperando en
// una cola de READY, lo reubica en la cola que corresponde a su nueva prioridad.
//
// Sirve tanto para HEREDAR (subir la prioridad del holder al tomar el mutex un
// proceso mas prioritario) como para RESTAURAR (volver a la prioridad original
// al liberar el mutex): en ambos casos es un cambio de prioridad + reubicacion.
//
// Casos segun donde este el proceso:
//   - EXEC/BLOCK/SUSP: no hay cola de READY que reordenar. Solo se cambia el
//     campo; cuando vuelva a READY, agregar_a_ready lo ubicara segun su
//     prioridad vigente.
//   - READY (CMN): se lo saca de su cola actual y se lo reencola en la de su
//     nueva prioridad.
//   - FIFO/RR: la prioridad no tiene injerencia en la planificacion, asi que
//     solo se registra el cambio (log obligatorio) sin reordenar.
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
        // Si la prioridad quedara fuera de rango no se pierde el proceso: se lo
        // devuelve a la cola de la que salio.
        if (indice < 0)
            indice = origen;
        queue_push(list_get(colas_ready, indice), pcb);
    }

    pthread_mutex_unlock(&mutex_ready);
}

// Selecciona el proximo proceso a ejecutar y define el quantum a usar.
t_pcb* seleccionar_pcb_ready(int* quantum) {
    t_pcb* pcb = NULL;

    pthread_mutex_lock(&mutex_ready);
    for (int prioridad = 0; prioridad < list_size(colas_ready); prioridad++) {
        t_queue* cola = list_get(colas_ready, prioridad);

        if (!queue_is_empty(cola)) {
            pcb = queue_pop(cola);
            *quantum = quantum_de_cola(prioridad);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    return pcb;
}

int quantum_de_cola(int prioridad) {
    char* algoritmo = list_get(algoritmos_colas, prioridad);

    if (algoritmo != NULL && strcmp(algoritmo, "RR") == 0)
        return obtener_quantum();

    return -1; // FIFO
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
}