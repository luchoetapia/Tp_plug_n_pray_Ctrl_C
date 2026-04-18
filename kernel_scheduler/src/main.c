#include <main.h>

int main(int argc, char* argv[]) {
    char* port;
    port = get_config("KERNEL_SCHEDULER_PORT");

    int servidor = iniciar_servidor(port);

    if (servidor < 0) {
        return 0;
    }

    logear_info("El kernel scheduler se levanto correctamente");

    int ker_mem_conexion = conexion_ker_mem();

    if (conexion_ker_mem == -1) {
        logear_error("No se pudo establecer conexion con el kernel memory");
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

    return 0;
}


int conexion_ker_mem() {
    char* ip = get_config("IP_KER_MEM");
    char* puerto = get_config("PORT_KER_MEM");

    int conexion = crear_conexion(ip, puerto);

    if (conexion < 0) {
        return -1;
    }

    logear_info("Conexion establecida con el kernel memory");

    enviar_identificacion_modulo(conexion, MODULO_KERNEL_MEMORY);
    return conexion;
}

char* get_config(char* clave) {
    t_config* config = config_create("./kernel_scheduler.config");
    if(!config) { return NULL; }

    char* resultado = NULL;

    if(config_has_property(config, clave)){
        char* value = config_get_string_value(config, clave);
        resultado = strdup(value) + '\0';
    }

    config_destroy(config);
    return resultado;
}