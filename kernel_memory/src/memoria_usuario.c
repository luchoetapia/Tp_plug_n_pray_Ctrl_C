#include <memoria_usuario.h>

bool hay_memoria_suficiente(int tamanio)
{
    pthread_mutex_lock(&mutex_memoria);

    int libre = memoria_total - memoria_usada;
    bool alcanza = libre >= tamanio;

    pthread_mutex_unlock(&mutex_memoria);

    return alcanza;
}

void reservar_memoria(int tamanio)
{
    pthread_mutex_lock(&mutex_memoria);
    memoria_usada += tamanio;
    pthread_mutex_unlock(&mutex_memoria);
}

uint32_t actualizar_memoria(uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_memoria);
    uint32_t inicio = memoria_total;
    memoria_total += tamanio;

    void* nueva_memoria = realloc(memoria_global, memoria_total);

    if(nueva_memoria == NULL)
    {
        pthread_mutex_unlock(&mutex_memoria);
        log_error(logger, "Error actualizando la memoria");

        return -1;
    }

    memoria_global = nueva_memoria;
    pthread_mutex_unlock(&mutex_memoria);

    return inicio;
}

bool escribir_memoria(uint32_t pid, uint32_t direccion_logica, void* datos, uint32_t tamanio)
{
    uint32_t direccion_fisica;
    if(!traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica)) return false;

    uint32_t bytes_restantes = tamanio;
    uint32_t dir_actual = direccion_fisica;
    uint32_t offset_datos = 0;

    while(bytes_restantes > 0)
    {
        t_memory_stick* stick = buscar_memory_stick(dir_actual);

        if(stick == NULL)
        {
            log_error(logger, "No existe Memory Stick para la dirección %u", dir_actual);
            return false;
        }

        uint32_t bytes_stick = bytes_hasta_fin_stick(stick, dir_actual);
        uint32_t bytes_a_escribir = bytes_restantes < bytes_stick ? bytes_restantes : bytes_stick;
        uint32_t offset_stick = obtener_offset_stick(stick, dir_actual);

        enviar_write_memory_stick(stick->socket, offset_stick, (char*)datos + offset_datos, bytes_a_escribir);

        if(!recibir_ok(stick->socket))
        {
            log_error(logger, "Error escribiendo en Memory Stick");
            return false;
        }

        bytes_restantes -= bytes_a_escribir;
        offset_datos += bytes_a_escribir;
        dir_actual += bytes_a_escribir;
    }

    return true;
}

bool leer_memoria(uint32_t pid, uint32_t direccion_logica, void* destino, uint32_t tamanio)
{
    uint32_t direccion_fisica;
    if(!traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica)) return false;

    uint32_t bytes_restantes = tamanio;
    uint32_t dir_actual = direccion_fisica;
    uint32_t offset_destino = 0;

    while(bytes_restantes > 0)
    {
        t_memory_stick* stick = buscar_memory_stick(dir_actual);

        if(stick == NULL)
        {
            log_error(logger, "No existe Memory Stick para la dirección %u", dir_actual);
            return false;
        }

        uint32_t bytes_stick = bytes_hasta_fin_stick(stick, dir_actual);
        uint32_t bytes_a_leer = bytes_restantes < bytes_stick ? bytes_restantes : bytes_stick;
        uint32_t offset_stick = obtener_offset_stick(stick, dir_actual);

        enviar_read_memory_stick(stick->socket, offset_stick, bytes_a_leer);

        int op = recibir_operacion(stick->socket);
        if(op != OP_MEM_READ_RES)
        {
            log_error(logger, "Respuesta inesperada");
            return false;
        }

        void* buffer = recibir_respuesta_read_memory_stick(stick->socket, &bytes_a_leer);

        memcpy((char*)destino + offset_destino, buffer, bytes_a_leer);
        free(buffer);

        bytes_restantes -= bytes_a_leer;
        offset_destino += bytes_a_leer;
        dir_actual += bytes_a_leer;
    }

    return true;
}