#include "conexiones/conexiones_cpu.h"

t_queue* cpus_disponibles;
t_queue* cpus_ocupados;
sem_t sem_cpus_disp;
sem_t sem_cpus_ocup;
pthread_mutex_t mutex_cpus_disp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cpus_ocup = PTHREAD_MUTEX_INITIALIZER;

void iniciar_conexiones_cpu() {
    cpus_disponibles = queue_create();
    cpus_ocupados = queue_create();
    sem_init(&sem_cpus_disp, 0, 0);
    sem_init(&sem_cpus_ocup, 0, 0);

    logear_info("Se iniciaron las colas de conexiones de cpu");
}

void agregar_cpu_nuevo(int* socket) {
    pthread_mutex_lock(&mutex_cpus_disp);
    queue_push(cpus_disponibles, socket);
    pthread_mutex_unlock(&mutex_cpus_disp);
    sem_post(&sem_cpus_disp);
    
    logear_info("Se guardo la nueva cpu %d en cpus disponibles", socket);
}

bool hay_cpu_disponible() {
    return queue_size(cpus_disponibles) > 0;
}

void enviar_proceso_a_cpu(uint32_t pid, int quantum) {
    sem_wait(&sem_cpus_disp);

    pthread_mutex_lock(&mutex_cpus_disp);
    int* socket = queue_pop(cpus_disponibles);
    pthread_mutex_unlock(&mutex_cpus_disp);

    if (socket == NULL) {
        logear_error("No se pudo obtener una CPU disponible para PID %u", pid);
        return;
    }

    logear_info("Enviando PID %u (quantum %d) a CPU fd %d", pid, quantum, *socket);
    enviar_proceso_a_ejecutar(*socket, pid, quantum);

    pthread_mutex_lock(&mutex_cpus_ocup);
    queue_push(cpus_ocupados, socket);
    pthread_mutex_unlock(&mutex_cpus_ocup);

    logear_info("Se ocupo la CPU %d", *socket);
}
