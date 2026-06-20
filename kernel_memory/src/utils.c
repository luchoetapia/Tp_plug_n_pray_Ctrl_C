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

void recibir_stdin(int socket, uint32_t* pid, int* size, uint32_t* direccion_logica, char** msg)
{
    int buffer_size;
    void* buffer = recibir_buffer(&buffer_size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(size, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(direccion_logica, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *msg = malloc(tamanio);
    memcpy(*msg, buffer + desplazamiento, tamanio);

    free(buffer);
}

void recibir_stdout(int socket, uint32_t* pid, int* size, uint32_t* direccion_logica)
{
    int buffer_size;
    void* buffer = recibir_buffer(&buffer_size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(size, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(direccion_logica, buffer + desplazamiento, tamanio);

    free(buffer);
}

void recibir_mem_alloc(int socket, uint32_t* pid, uint32_t* id_segmento, int* size)
{
    int buffer_size;
    void* buffer = recibir_buffer(&buffer_size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(id_segmento, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(size, buffer + desplazamiento, tamanio);

    free(buffer);
}

void recibir_mem_free(int socket, uint32_t* pid, uint32_t* id_segmento)
{
    int buffer_size;
    void* buffer = recibir_buffer(&buffer_size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(id_segmento, buffer + desplazamiento, tamanio);

    free(buffer);
}