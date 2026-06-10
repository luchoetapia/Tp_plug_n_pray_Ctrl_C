#include <main.h>

int main(int argc, char* argv[]) {
    iniciar_logger();
    
    char* port;
    port = get_config("KERNEL_SCHEDULER_PORT");

    int servidor = iniciar_servidor(port);

    if (servidor < 0) {
        return 0;
    }

    int socket_ker_mem = conexion_ker_mem();
    if (socket_ker_mem == -1) {
        return -1;
    }

    guardar_socket_ker_mem(socket_ker_mem);
    iniciar_colas_planificador();
    iniciar_conexiones_cpu();
    iniciar_dic_syscalls();
    iniciar_colas_io_sleep();
    iniciar_colas_io_stdin();
    iniciar_colas_io_stdout();

    pthread_t thread_proceso_0;
    pthread_create(&thread_proceso_0, NULL, (void*) iniciar_proceso_0, NULL);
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

    if (conexion < 0) {
        logear_error("No se pudo conecctar a kernel memory");
        return -1;
    }

    logear_info("## Conectado a kernel memory");
    enviar_identificacion_modulo(conexion, MODULO_KERNEL_SCHEDULER);

    pthread_t thread;
    int* socket = malloc(sizeof(int));
    *socket = conexion;

    pthread_create(&thread, NULL, hilo_ker_mem, socket);
    pthread_detach(thread);
    
    return conexion;
}


void* iniciar_proceso_0() {
    char* path = get_config("PATH_PROCESO0");

    if (path == NULL) {
        logear_error("No se encontro el PATH_PROCESO0 en la configuracion");
        return NULL;
    }

    uint32_t pid = nuevo_proceso(path, 0);
    solicitar_creacion_a_ker_mem(pid, path);
    new_a_ready();

    return NULL;
}