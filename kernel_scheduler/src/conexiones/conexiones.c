#include "conexiones/conexiones.h"

int socket_ker_mem;
t_queue* cpus_disponibles;
t_queue* cpus_ocupados;
t_queue* ios_disponibles;
t_queue* ios_ocupados;

pthread_mutex_t mutex_cpus_disponibles;
pthread_mutex_t mutex_cpus_ocupados;
pthread_mutex_t mutex_ios_disponibles;
pthread_mutex_t mutex_ios_ocupados;

sem_t sem_cpus_disponibles;
sem_t sem_cpus_ocupados;
sem_t sem_ios_disponibles;
sem_t sem_ios_ocupados;

void inicializar_colas_conexiones() {
    cpus_disponibles = queue_create();
    cpus_ocupados = queue_create();
    ios_disponibles = queue_create();
    ios_ocupados = queue_create();

    pthread_mutex_init(&mutex_cpus_disponibles, NULL);
    pthread_mutex_init(&mutex_cpus_ocupados, NULL);
    pthread_mutex_init(&mutex_ios_disponibles, NULL);
    pthread_mutex_init(&mutex_cpus_ocupados, NULL);

    sem_init(&sem_cpus_disponibles, 0, 0);
    sem_init(&sem_cpus_ocupados, 0, 0);
    sem_init(&sem_ios_disponibles, 0, 0);
    sem_init(&sem_ios_ocupados, 0, 0);
}

void agregar_cpu_nuevo(int conexion_cpu) {
    pthread_mutex_lock(&mutex_cpus_disponibles);
    queue_push(cpus_disponibles, &conexion_cpu);
    pthread_mutex_unlock(&mutex_cpus_disponibles);

    logear_info("Se agrego la conexoion %d de cpu a la cola de CPU", conexion_cpu);
    sem_post(&sem_cpus_disponibles);
}

void agregar_io_nuevo(int conexion_io) {
    pthread_mutex_lock(&mutex_ios_disponibles);
    queue_push(ios_disponibles, &conexion_io);
    pthread_mutex_unlock(&mutex_ios_disponibles);

    logear_info("Se agrego la conexoion %d de io a la cola de IO", conexion_io);
    sem_post(&sem_ios_disponibles);
}

int obtener_cpu_libre() {
    pthread_mutex_lock(&mutex_cpus_disponibles);
    int conexion_cpu = (int)(intptr_t) queue_pop(cpus_disponibles);
    pthread_mutex_unlock(&mutex_cpus_disponibles);

    pthread_mutex_lock(&mutex_cpus_ocupados);
    queue_push(cpus_ocupados, (void*)(intptr_t) conexion_cpu);
    pthread_mutex_unlock(&mutex_cpus_ocupados);

    sem_wait(&sem_cpus_disponibles);
    sem_post(&sem_cpus_ocupados);

    logear_info("El CPU en la conexion %d paso a estar ocupada", conexion_cpu);
    return conexion_cpu;
}

void liberar_cpu(int conexion_cpu) {
    bool _es_la_conexion_buscada(void* elemento) {
        return (int)(intptr_t)elemento == conexion_cpu;
    }

    pthread_mutex_lock(&mutex_cpus_ocupados);
    void* encontrado = list_remove_by_condition(
        cpus_ocupados->elements, _es_la_conexion_buscada
    );
    pthread_mutex_unlock(&mutex_cpus_ocupados);

    if (encontrado == NULL) {
        logear_error("No se encontro la conexion %d para desbloquear", conexion_cpu);
        return;
    }


    int conexion_a_liberar = (int)(intptr_t)encontrado;

    pthread_mutex_lock(&mutex_cpus_disponibles);
    queue_push(cpus_disponibles, (void*)(intptr_t)conexion_a_liberar);
    pthread_mutex_unlock(&mutex_cpus_disponibles);

    logear_info("El CPU en la conexion %d paso a estar libre", conexion_a_liberar);

    // Actualizar semaforo
    sem_wait(&sem_cpus_ocupados);
    sem_post(&sem_cpus_disponibles);
}

bool hay_io_libre() {
    return queue_size(ios_disponibles) > 0;
}

int obtener_io_libre() {
    sem_wait(&sem_ios_disponibles);

    pthread_mutex_lock(&mutex_ios_disponibles);
    int conexion_io = (int)(intptr_t) queue_pop(ios_disponibles);
    pthread_mutex_unlock(&mutex_ios_disponibles);

    pthread_mutex_lock(&mutex_ios_ocupados);
    queue_push(ios_ocupados, &conexion_io);
    pthread_mutex_unlock(&mutex_ios_ocupados);

    sem_post(&sem_ios_disponibles);

    logear_info("El IO en la conexion %d paso a estar ocupado", conexion_io);
    return conexion_io;
}