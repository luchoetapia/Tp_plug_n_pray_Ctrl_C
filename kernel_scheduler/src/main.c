#include <main.h>

int main(int argc, char* argv[]) {
    char* port;
    /*char* log_level;
    char* planification_algoritmh;
    char* queues_algoritmh;
    char* rr_quantum;
    char* queue_preemption;
    char* suspension_timeout;*/

    port = get_config("KERNEL_SCHEDULER_PORT");
    /*log_level = get_config("LOG_LEVEL");
    planification_algoritmh = get_config("PLANIFICATION_ALGORITHM");
    queues_algoritmh = get_config("QUEUES_ALGORITHMS");
    rr_quantum = get_config("RR_QUANTUM");
    queue_preemption = get_config("QUEUE_PREEMPTION");
    suspension_timeout = get_config("SUSPENSION_TIMEOUT");*/

    int servidor = iniciar_servidor(port);

    if (servidor < 0) {
        return 0;
    }

    logear_info("El kernel scheduler se levanto correctamente");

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