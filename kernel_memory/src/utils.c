#include <utils.h>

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

t_config *iniciar_config(char* path)
{
    t_config *nuevo_config;
    nuevo_config = config_create(path); //  ./kernel_memory.config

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

void avisar_cpus_nuevo_memory_stick(char *ip, char *puerto, uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_clientes);

    // copio los sockets primero
    t_list *sockets_cpu = list_create();

    for (int i = 0; i < list_size(clientes_conectados); i++)
    {
        t_cliente *cliente = list_get(clientes_conectados, i);

        if (cliente->modulo == MODULO_CPU)
        {
            list_add(sockets_cpu, (void *)(long)cliente->socket);
        }
    }

    pthread_mutex_unlock(&mutex_clientes);

    // luego envío fuera del lock
    for (int i = 0; i < list_size(sockets_cpu); i++)
    {
        int socket = (int)(long)list_get(sockets_cpu, i);
        enviar_info_memory_stick(socket, ip, puerto, tamanio);
    }

    list_destroy(sockets_cpu);
}

void guardar_memory_stick(char* ip, char* puerto, uint32_t tamanio)
{
    t_memory_stick* stick = malloc(sizeof(t_memory_stick));
    stick->socket = crear_conexion(ip, puerto);
    stick->tamanio = tamanio;

    pthread_mutex_lock(&mutex_memoria);
    uint32_t inicio = memoria_total;
    memoria_total += tamanio;

    memoria_global = realloc(memoria_global, memoria_total);
    pthread_mutex_unlock(&mutex_memoria);

    pthread_mutex_lock(&mutex_m_sticks);
    list_add(memory_sticks, stick);
    pthread_mutex_unlock(&mutex_m_sticks);
}

void notificar_kernel_scheduler_mem_disp()
{
    t_cliente* cliente = buscar_cliente_por_modulo(MODULO_KERNEL_SCHEDULER);

    enviar_notificacion_mas_memoria_disponible(cliente->socket);
}