#include <main.h>

t_queue* cola_respuestas_memoria;
pthread_mutex_t mutex_resp_memoria;
sem_t sem_resp_memoria;

int main(int argc, char* argv[]) {
    iniciar_logger();

    cola_respuestas_memoria = queue_create();
    pthread_mutex_init(&mutex_resp_memoria, NULL);
    sem_init(&sem_resp_memoria, 0, 0);
    
    char* port;
    port = get_config("KERNEL_SCHEDULER_PORT");

    int servidor = iniciar_servidor(port);

    if (servidor < 0) {
        return 0;
    }

    logear_info("El kernel scheduler se levanto correctamente en el puerto %s", port);

    int ker_mem_conexion = conexion_ker_mem();

    if (ker_mem_conexion == -1) {
        return -1;
    }

    inicializar_colas();
    inicializar_colas_conexiones();

    int* socket_km_new_ready = malloc(sizeof(int));
    *socket_km_new_ready = ker_mem_conexion;

    pthread_t thread_new_to_ready;
    pthread_create(&thread_new_to_ready, NULL, new_to_ready, socket_km_new_ready);    
    pthread_detach(thread_new_to_ready);

    pthread_t thread_proceso_0;
    pthread_create(&thread_proceso_0, NULL, (void*) iniciar_proceso_0, NULL);
    pthread_detach(thread_proceso_0);

    while (1) {
        pthread_t thread;
        int* conexion = malloc(sizeof(int));

        *conexion = esperar_cliente(servidor);

        if (*conexion < 0) {
            logear_error("Hubo un error al recibir al cliente");
            free(conexion);
            continue;
        }

        logear_info("Se conecto un nuevo cliente");

        pthread_create(&thread, NULL, reconocer_cliente, conexion);
        pthread_detach(thread);
    }

    finalizar_logger();
    return 0;
}


int conexion_ker_mem() {
    char* ip = get_config("IP_KER_MEM");
    char* puerto = get_config("PORT_KER_MEM");

    int* conexion = malloc(sizeof(int));
    *conexion = crear_conexion(ip, puerto);

    if (*conexion < 0) {
        logear_error("No se pudo establecer conexion con el kernel memory");
        free(conexion);
        return -1;
    }

    logear_info("Conexion establecida con el kernel memory");
    enviar_identificacion_modulo(*conexion, MODULO_KERNEL_SCHEDULER);

    pthread_t thread;
    pthread_create(&thread, NULL, hilo_ker_mem, conexion);
    pthread_detach(thread);
    
    return *conexion;
}


void* iniciar_proceso_0() {
    sem_wait(&sem_cpus_disponibles);

    char* proceso_0 = get_config("PATH_PROCESO0");

    if (proceso_0 == NULL) {
        logear_error("No se encontro el PATH_PROCESO0 en la configuracion");
        return NULL;
    }

    t_pcb* pcb = crear_pcb(proceso_0, 0);
    
    // Encolar en new
    pthread_mutex_lock(&mutex_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    sem_post(&sem_procesos_en_new);

    logear_info("Se encolo en new el proceso 0");
    return NULL;
}