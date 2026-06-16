#include "main.h"

t_log *logger;

t_list *clientes_conectados;
pthread_mutex_t mutex_clientes;

t_list* memory_sticks;
pthread_mutex_t mutex_m_sticks;

pthread_mutex_t mutex_programas;
t_list* programas;

int memoria_total = 0;
int memoria_usada = 0;
pthread_mutex_t mutex_memoria;
char* memoria_global = NULL;

t_list* contextos;
pthread_mutex_t mutex_contextos;
pthread_mutex_t mutex_tabla_segmentos;

t_list* huecos;
pthread_mutex_t mutex_huecos;

t_list* segmentos_memoria;
pthread_mutex_t mutex_segmentos;

t_config_kernel_memory* config_kmemory;

int main(int argc, char *argv[])
{
    clientes_conectados = list_create();
    pthread_mutex_init(&mutex_clientes, NULL);

    memory_sticks = list_create();
    pthread_mutex_init(&mutex_m_sticks, NULL);

    programas = list_create();
    pthread_mutex_init(&mutex_programas, NULL);

    memoria_global = malloc(memoria_total);
    pthread_mutex_init(&mutex_memoria, NULL);

    contextos = list_create();
    pthread_mutex_init(&mutex_contextos, NULL);
    pthread_mutex_init(&mutex_tabla_segmentos, NULL);

    huecos = list_create();
    pthread_mutex_init(&mutex_huecos, NULL);

    segmentos_memoria = list_create();
    pthread_mutex_init(&mutex_segmentos, NULL);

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

    log_info(logger, "Kernel Memory se encuentra levantado esperando clientes");

    while (1)
    {
        int client_df = esperar_cliente(server_df);

        log_info(logger, "Se conectó un cliente");

        pthread_t hilo;

        int *pclient = malloc(sizeof(int));
        *pclient = client_df;

        pthread_create(&hilo, NULL, atender_cliente, pclient);
        pthread_detach(hilo);
    }

    terminar_servidor(server_df, logger, config);

    return EXIT_SUCCESS;
}

void terminar_servidor(int server_df, t_log *logger, t_config *config)
{
    pthread_mutex_lock(&mutex_clientes);

    void _destroy_cliente(void *elem)
    {
        free(elem);
    }

    list_destroy_and_destroy_elements(clientes_conectados, _destroy_cliente);

    pthread_mutex_unlock(&mutex_clientes);

    pthread_mutex_destroy(&mutex_clientes);

    close(server_df);
    log_destroy(logger);
    config_destroy(config);
}