#include <main.h>

int main(int argc, char* argv[]) {
    char* path_config = argv[1];
    iniciar_logger();
    logear_info("path confi %s", path_config);
    iniciar_config(path_config);

    // Conectarme a KM
    char* port;
    port = get_config("KERNEL_SCHEDULER_PORT");

    int socket_ker_mem = conexion_ker_mem();
    if (socket_ker_mem == -1) {
        return -1;
    }

    guardar_socket_ker_mem(socket_ker_mem);

    // Iniciar servidor y colas de KS
    int servidor = iniciar_servidor(port);
    if (servidor < 0) {
        return 0;
    }

    iniciar_colas_planificador();
    iniciar_conexiones_cpu();
    iniciar_dic_syscalls();
    inicializar_lista_mutex();
    iniciar_colas_io_sleep();
    iniciar_colas_io_stdin();
    iniciar_colas_io_stdout();

    // Iniciar proceso 0
    char* path = argv[2];

    pthread_t thread_proceso_0;
    pthread_create(&thread_proceso_0, NULL, (void*) iniciar_proceso_0, path);
    pthread_detach(thread_proceso_0);

    logear_info("El kernel scheduler se levanto correctamente en el puerto %s", port);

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

    int conexion = crear_conexion(ip, puerto);
    free(ip);
    free(puerto);

    if (conexion < 0) {
        logear_error("No se pudo conectar a kernel memory");
        return -1;
    }

    logear_info("## Conectado a Kernel Memory");
    enviar_identificacion_modulo(conexion, MODULO_KERNEL_SCHEDULER);

    pthread_t thread;
    int* socket = malloc(sizeof(int));
    *socket = conexion;

    pthread_create(&thread, NULL, hilo_ker_mem, socket);
    pthread_detach(thread);
    
    return conexion;
}


void* iniciar_proceso_0(void* arg) {
    char* path = (char*) arg;

    if (path == NULL) {
        logear_error("No se encontro el PATH_PROCESO0 en la configuracion");
        return NULL;
    }

    nuevo_proceso(path, 0);
    new_a_ready();

    return NULL;
}