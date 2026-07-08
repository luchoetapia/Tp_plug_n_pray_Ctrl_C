#include "main.h"

t_log *logger;

t_list *clientes_conectados;
pthread_mutex_t mutex_clientes;

t_list* memory_sticks;
pthread_mutex_t mutex_m_sticks;
uint32_t tope_global_m_sticks;

pthread_mutex_t mutex_programas;
t_list* programas;

t_list* contextos;
pthread_mutex_t mutex_contextos;
pthread_mutex_t mutex_tabla_segmentos;

t_list* huecos;
pthread_mutex_t mutex_huecos;

t_list* segmentos_memoria;
pthread_mutex_t mutex_segmentos;

pthread_mutex_t mutex_memoria;

t_config_kernel_memory* config_kmemory;

int main(int argc, char *argv[])
{
    clientes_conectados = list_create();
    pthread_mutex_init(&mutex_clientes, NULL);

    memory_sticks = list_create();
    pthread_mutex_init(&mutex_m_sticks, NULL);
    tope_global_m_sticks = 0;

    programas = list_create();
    pthread_mutex_init(&mutex_programas, NULL);

    contextos = list_create();
    pthread_mutex_init(&mutex_contextos, NULL);
    pthread_mutex_init(&mutex_tabla_segmentos, NULL);

    huecos = list_create();
    pthread_mutex_init(&mutex_huecos, NULL);

    segmentos_memoria = list_create();
    pthread_mutex_init(&mutex_segmentos, NULL);

    pthread_mutex_init(&mutex_memoria, NULL);

    inicializar_conexion_swap();
    inicializar_admin_swap();

    config_kmemory = malloc(sizeof(t_config_kernel_memory));
    t_config *config = iniciar_config(argv[1]);

    config_kmemory->log_level = leer_config_basico(config, "LOG_LEVEL");
    t_log_level log_level = obtener_log_level(config_kmemory->log_level);
    logger = iniciar_logger(log_level);
    log_info(logger, "Logger andando");

    leer_config(config, "VALOR_PRUEBA", logger);

    config_kmemory->puerto = leer_config(config, "KMEMORY_PORT", logger);
    config_kmemory->segment_max_size = leer_config(config, "SEGMENT_MAX_SIZE", logger);
    config_kmemory->allocation_strategy = leer_config(config, "ALLOCATION_STRATEGY", logger);
    config_kmemory->instruction_delay = leer_config(config, "INSTRUCTION_DELAY", logger);
    config_kmemory->compaction_delay = leer_config(config, "COMPACTION_DELAY", logger);
    config_kmemory->scripts_basepath = leer_config(config, "SCRIPTS_BASEPATH", logger);

    int server_df = iniciar_servidor(config_kmemory->puerto);

    if (server_df < 0) {
        log_error(logger, "No se pudo levantar el servidor en el puerto %s. Abortando.", config_kmemory->puerto);
        return EXIT_FAILURE;
    }

    log_info(logger, "Kernel Memory se encuentra levantado esperando clientes");

    while (1)
    {
        int client_df = esperar_cliente(server_df);

        if (client_df < 0) {
            log_error(logger, "Error al aceptar cliente: %s", strerror(errno));
            continue;
        }

        log_info(logger, "Se conectó un cliente");

        pthread_t hilo;

        int *pclient = malloc(sizeof(int));
        *pclient = client_df;

        pthread_create(&hilo, NULL, atender_cliente, pclient);
        pthread_detach(hilo);
    }

    return EXIT_SUCCESS;
}