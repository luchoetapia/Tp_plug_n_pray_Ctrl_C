#include "main.h"

t_log* logger;
t_list* clientes_conectados;
pthread_mutex_t mutex_clientes;

int main(int argc, char *argv[])
{
    char *puerto;
    char *log_level_str;
    char *segment_max_size;
    char *allocation_strategy;
    char *instruction_delay;
    char *compaction_delay;
    char *scripts_basepath;

    clientes_conectados = list_create();
    pthread_mutex_init(&mutex_clientes, NULL);

    t_config *config = iniciar_config();

    log_level_str = leer_config_basico(config, "LOG_LEVEL");
    t_log_level log_level = obtener_log_level(log_level_str);
    logger = iniciar_logger(log_level);
    log_info(logger, "Logger andando");

    leer_config(config, "VALOR_PRUEBA", logger);

    puerto = leer_config(config, "KMEMORY_PORT", logger);
    segment_max_size = leer_config(config, "SEGMENT_MAX_SIZE", logger);
    allocation_strategy = leer_config(config, "ALLOCATION_STRATEGY", logger);
    instruction_delay = leer_config(config, "INSTRUCTION_DELAY", logger);
    compaction_delay = leer_config(config, "COMPACTION_DELAY", logger);
    scripts_basepath = leer_config(config, "SCRIPTS_BASEPATH", logger);


    int server_df = iniciar_servidor(puerto);

    log_info(logger, "Kernel Memory se encuentra levantado");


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

void terminar_servidor(int server_df, t_log *logger, t_config* config)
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

t_log *iniciar_logger(t_log_level log_level)
{
    t_log *logger;

    logger = log_create("kernel_memory.log", "KernelMemory", true, log_level);

    if (logger == NULL)
    {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }

    return logger;
}

t_config *iniciar_config(void)
{
    t_config *nuevo_config;
    nuevo_config = config_create("./kernel_memory.config");

    if (nuevo_config == NULL)
    {
        printf("No se pudo leer el archivo de configuración\n");
        exit(EXIT_FAILURE);
    }

    return nuevo_config;
}

char *leer_config(t_config *config, char *valor, t_log *logger)
{
    if (config_has_property(config, valor))
    {
        char *aux = config_get_string_value(config, valor);
        log_info(logger, "Leyendo valor %s de .config: %s", valor, aux);
        return aux;
    }
    else
    {
        log_error(logger, "No se encontró la propiedad %s en el archivo de configuración.", valor);
        return NULL;
    }
}

char *leer_config_basico(t_config *config, char *clave)
{
    if (config_has_property(config, clave))
    {
        return config_get_string_value(config, clave);
    }
    else
    {
        printf("No se encontró la propiedad %s\n", clave);
        return NULL;
    }
}

t_log_level obtener_log_level(char *level_str)
{
    if (strcmp(level_str, "TRACE") == 0)
        return LOG_LEVEL_TRACE;
    if (strcmp(level_str, "DEBUG") == 0)
        return LOG_LEVEL_DEBUG;
    if (strcmp(level_str, "INFO") == 0)
        return LOG_LEVEL_INFO;
    if (strcmp(level_str, "WARNING") == 0)
        return LOG_LEVEL_WARNING;
    if (strcmp(level_str, "ERROR") == 0)
        return LOG_LEVEL_ERROR;

    return LOG_LEVEL_INFO; // default
}

void *atender_cliente(void *arg)
{
    int client_df = *(int *)arg;
    free(arg);

    int op = recibir_operacion(client_df);

    if (op != OP_IDENTIFICACION_MODULO)
    {
        close(client_df);
        return NULL;
    }

    t_modulo modulo = recibir_modulo(client_df);

    t_cliente *cliente = malloc(sizeof(t_cliente));
    cliente->socket = client_df;
    cliente->modulo = modulo;

    pthread_mutex_lock(&mutex_clientes);
    list_add(clientes_conectados, cliente);
    pthread_mutex_unlock(&mutex_clientes);

    log_info(logger, "Cliente conectado: socket=%d modulo=%d", client_df, modulo);

    while (1)
    {
        int op = recibir_operacion(client_df);

        if (op <= 0)
        {
            log_info(logger, "Cliente desconectado: %d", client_df);
            break;
        }

        switch (op)
        {
        case OP_MENSAJE:
            char *msg = recibir_string(client_df);
            log_info(logger, "Mensaje recibido: %s", msg);
            free(msg);
            break;

        default:
            log_warning(logger, "Operacion desconocida");
            break;
        }
    }

    pthread_mutex_lock(&mutex_clientes);

    // buscar y eliminar el cliente de la lista
    bool _mismo_cliente(void *elem)
    {
        return ((t_cliente *)elem)->socket == client_df;
    }

    t_cliente *cliente_removido = list_remove_by_condition(clientes_conectados, _mismo_cliente);

    pthread_mutex_unlock(&mutex_clientes);

    // liberar memoria
    if (cliente != NULL)
    {
        free(cliente_removido);
    }

    close(client_df);
    return NULL;
}

t_cliente *buscar_cliente_por_modulo(t_modulo modulo)
{
    bool _es_del_modulo(void *elem)
    {
        return ((t_cliente *)elem)->modulo == modulo;
    }

    pthread_mutex_lock(&mutex_clientes);
    t_cliente *encontrado = list_find(clientes_conectados, _es_del_modulo);
    pthread_mutex_unlock(&mutex_clientes);

    return encontrado;
}