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

        pthread_mutex_lock(&mutex_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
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
    if (hay_cpu_disponible()) {
        char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
        int quantum;

        if (strcmp(algoritmo, "FIFO") == 0)
            quantum = -1;
        else if (strcmp(algoritmo, "RR") == 0) {
            quantum = obtener_quantum();
        }
        else {
            logear_error("No se conoce el algoritmo %s", algoritmo);
            return;
        }

        pthread_mutex_lock(&mutex_ready);
        t_pcb* pcb = queue_pop(cola_ready);
        pthread_mutex_unlock(&mutex_ready);

        enviar_proceso_a_cpu(pcb -> pid, quantum);
        pcb = cambiar_estado_pcb(pcb, EXEC);

        pthread_mutex_lock(&mutex_exec);
        queue_push(cola_exec, pcb);
        pthread_mutex_unlock(&mutex_exec);
    }

    else {
        logear_info("No hay CPU disponible actualmente");
    }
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
    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);
    pthread_mutex_unlock(&mutex_exec);

    pcb = cambiar_estado_pcb(pcb, READY);

    pthread_mutex_lock(&mutex_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_ready);
}