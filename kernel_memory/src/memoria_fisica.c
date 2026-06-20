#include <memoria_fisica.h>

bool leer_memoria_fisica(uint32_t direccion_fisica, void* destino, uint32_t tamanio)
{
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
        if(op != OP_MEM_READ)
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

bool escribir_memoria_fisica(uint32_t direccion_fisica, void* datos, uint32_t tamanio)
{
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

uint32_t memoria_libre()
{
    uint32_t libre = 0;

    pthread_mutex_lock(&mutex_huecos);

    for(int i = 0; i < list_size(huecos); i++)
    {
        t_hueco* hueco = list_get(huecos, i);
        libre += hueco->tamanio;
    }

    pthread_mutex_unlock(&mutex_huecos);

    return libre;
}

uint32_t memoria_total()
{
    uint32_t total = 0;

    pthread_mutex_lock(&mutex_m_sticks);

    for(int i = 0; i < list_size(memory_sticks); i++)
    {
        t_memory_stick* stick = list_get(memory_sticks, i);
        total += stick->tamanio;
    }

    pthread_mutex_unlock(&mutex_m_sticks);

    return total;
}