#include <main.h>

int main(int argc, char* argv[]) {
    iniciar_logger();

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

        pthread_create(&thread, NULL, (void*) reconocer_cliente, conexion);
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
    enviar_identificacion_modulo(conexion, MODULO_KERNEL_MEMORY);

    pthread_t thread;
    pthread_create(&thread, NULL, (void*) hilo_ker_mem, conexion);
    pthread_detach(thread);
    
    return *conexion;
}