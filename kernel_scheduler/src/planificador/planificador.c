#include "planificador/planificador.h"

// Colas y semaforos
// Largo plazo
t_queue* cola_new;
sem_t sem_new;
pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;

// Corto plazo
t_queue* cola_ready;
t_queue* cola_exec;
t_queue* cola_block;
sem_t sem_ready;
sem_t sem_exec;
sem_t sem_block;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block = PTHREAD_MUTEX_INITIALIZER;

// Mediano plazo
t_queue* cola_block_susp;
t_queue* cola_block_ready;
sem_t sem_block_susp;
sem_t sem_block_ready;
pthread_mutex_t mutex_block_susp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block_ready = PTHREAD_MUTEX_INITIALIZER;

// Colas Multinivel
t_list* colas_multinivel;
t_list* algoritmos_colas;
pthread_mutex_t mutex_multinivel = PTHREAD_MUTEX_INITIALIZER;

// Funciones internas de las colas multinivel
static void iniciar_colas_multinivel();
static t_pcb* seleccionar_pcb_ready(int* quantum);
static t_pcb* sacar_de_colas_multinivel(int* quantum);
static int quantum_de_cola(int prioridad);
static bool desalojo_entre_colas_habilitado();
static void intentar_desalojo_por_prioridad(t_pcb* nuevo);

void iniciar_colas_planificador() {
    cola_new = queue_create();
    cola_ready = queue_create();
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

    if (es_algoritmo_cmn()) {
        iniciar_colas_multinivel();
    }

    logear_info("Se inicializaron las colas de estados en el planificador");
}

uint32_t nuevo_proceso(char* path, uint32_t prioridad) {
    t_pcb* pcb = crear_pcb(path, prioridad);
    uint32_t pid = pcb -> pid;
    // agregar a new
    pthread_mutex_lock(&mutex_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    logear_info("Se agrego a la cola NEW el proceso %d", pcb -> pid);
    return pid;
}

// PLANIFICADOR - LARGO PLAZO
void new_a_ready() {
    pthread_mutex_lock(&mutex_new);
    t_pcb* pcb = queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_new);

    bool se_puede_crear = solicitar_creacion_a_ker_mem(pcb -> pid, pcb -> path);

    if (se_puede_crear) {
        pcb = cambiar_estado_pcb(pcb, READY);
        agregar_a_ready(pcb);
    }

    else {
        logear_info("No se pudo pasar el proceso %d a READY", pcb -> pid);

        // Se vuelve a guardar en new al principio de la cola   
        pthread_mutex_lock(&mutex_new);
        list_add_in_index(cola_new->elements, 0, pcb);
        pthread_mutex_unlock(&mutex_new);
    };
}

void exec_a_exit(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    pcb = cambiar_estado_pcb(pcb, EXIT);
    free(pcb);
}

// PLANIFICADOR - CORTO PLAZO (Grado de multiprogramacion)
int obtener_quantum() {
    char* config_quantum = get_config("RR_QUANTUM");

    if (!config_quantum) {
        logear_error("No se encontro el quantum en config");
        return 0;
    }

    int quantum = atoi(config_quantum);
    return quantum;
}

void ready_a_exec() {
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
}

void block_a_ready(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    pthread_mutex_lock(&mutex_block);
    t_pcb* pcb = list_remove_by_condition(cola_block->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_block);

    pcb = cambiar_estado_pcb(pcb, READY);
    agregar_a_ready(pcb);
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

// PLANIFICADOR - CORTO PLAZO (Colas Multinivel)

bool es_algoritmo_cmn() {
    char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
    bool resultado = (algoritmo != NULL && strcmp(algoritmo, "CMN") == 0);
    free(algoritmo);
    return resultado;
}

// Crea una cola por cada algoritmo definido en QUEUES_ALGORITHMS.
// El indice de cada cola representa el nivel de prioridad (0 = mas prioritaria).
static void iniciar_colas_multinivel() {
    colas_multinivel = list_create();
    algoritmos_colas = list_create();

    char* raw = get_config("QUEUES_ALGORITHMS");
    if (raw == NULL) {
        logear_error("No se encontro QUEUES_ALGORITHMS en config");
        return;
    }

    char** algoritmos = string_get_string_as_array(raw); // parsea "[FIFO,RR,...]"
    for (int i = 0; algoritmos[i] != NULL; i++) {
        list_add(algoritmos_colas, strdup(algoritmos[i]));
        list_add(colas_multinivel, queue_create());
    }

    logear_info("Se inicializaron %d colas multinivel", list_size(colas_multinivel));

    string_array_destroy(algoritmos);
    free(raw);
}

// Encola el proceso en la cola que corresponde a su prioridad (si es CMN),
// o en la cola READY unica (FIFO / RR).
void agregar_a_ready(t_pcb* pcb) {
    if (!es_algoritmo_cmn()) {
        pthread_mutex_lock(&mutex_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
        return;
    }

    uint32_t prioridad = pcb -> prioridad;
    int cantidad_colas = list_size(colas_multinivel);

    // No se planifican prioridades fuera del rango definido por config
    if (prioridad >= (uint32_t) cantidad_colas) {
        logear_error("No se planifica el proceso %d: prioridad %d fuera del rango de colas [0, %d)",
                     pcb -> pid, prioridad, cantidad_colas);
        return;
    }

    pthread_mutex_lock(&mutex_multinivel);
    t_queue* cola = list_get(colas_multinivel, prioridad);
    queue_push(cola, pcb);
    pthread_mutex_unlock(&mutex_multinivel);

    // Desalojo por cola mas prioritaria, si esta habilitado por config
    intentar_desalojo_por_prioridad(pcb);
}

// Indica si el desalojo entre colas esta habilitado.
static bool desalojo_entre_colas_habilitado() {
    char* valor = get_config("QUEUE_PREEMPTION");
    bool resultado = (valor != NULL && strcmp(valor, "TRUE") == 0);
    if (valor != NULL) free(valor);
    return resultado;
}

// Desalojo por cola mas prioritaria
static void intentar_desalojo_por_prioridad(t_pcb* nuevo) {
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

// Selecciona el proximo proceso a ejecutar y define el quantum a usar.
static t_pcb* seleccionar_pcb_ready(int* quantum) {
    char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
    if (algoritmo == NULL) {
        logear_error("No se encontro el algoritmo de planificacion en config");
        return NULL;
    }

    t_pcb* pcb = NULL;

    if (strcmp(algoritmo, "CMN") == 0) {
        pcb = sacar_de_colas_multinivel(quantum);
    }
    else if (strcmp(algoritmo, "FIFO") == 0 || strcmp(algoritmo, "RR") == 0) {
        *quantum = (strcmp(algoritmo, "RR") == 0) ? obtener_quantum() : -1;

        pthread_mutex_lock(&mutex_ready);
        pcb = queue_pop(cola_ready);
        pthread_mutex_unlock(&mutex_ready);
    }
    else {
        logear_error("No se conoce el algoritmo %s", algoritmo);
    }

    free(algoritmo);
    return pcb;
}

// Recorre las colas de mayor a menor prioridad y devuelve el primer proceso
// encontrado, junto con el quantum correspondiente al algoritmo de su cola.
static t_pcb* sacar_de_colas_multinivel(int* quantum) {
    t_pcb* pcb = NULL;

    pthread_mutex_lock(&mutex_multinivel);
    for (int prioridad = 0; prioridad < list_size(colas_multinivel); prioridad++) {
        t_queue* cola = list_get(colas_multinivel, prioridad);

        if (!queue_is_empty(cola)) {
            pcb = queue_pop(cola);
            *quantum = quantum_de_cola(prioridad);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_multinivel);

    return pcb;
}

// Devuelve el quantum segun el algoritmo configurado para la cola:
// RR usa RR_QUANTUM, FIFO no tiene desalojo por quantum (-1).
static int quantum_de_cola(int prioridad) {
    char* algoritmo = list_get(algoritmos_colas, prioridad);

    if (algoritmo != NULL && strcmp(algoritmo, "RR") == 0)
        return obtener_quantum();

    return -1; // FIFO
}