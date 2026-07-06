#include <memoria_usuario.h>

bool hay_memoria_suficiente(uint32_t tamanio)
{
    // Consulta pura de admisión: alcanza con que el espacio TOTAL libre entre,
    // porque la compactación (si hiciera falta) se dispara recién en el MEM_ALLOC
    // real vía asignar_segmento(). Compactar acá congelaría CPUs/planificador y
    // aplicaría compaction_delay solo para responder una consulta.
    return memoria_libre() >= tamanio;
}

// Crea un segmento; si no hay un hueco contiguo pero sí espacio total
// disponible (memoria fragmentada), dispara una compactación y reintenta.
bool asignar_segmento(uint32_t pid, uint32_t id_segmento, uint32_t tamanio)
{
    if(crear_segmento(pid, id_segmento, tamanio)) return true;

    // ¿Hay espacio total suficiente pero fragmentado? -> compactar y reintentar.
    if(memoria_libre() >= tamanio)
    {
        if(!compactar_memoria()) return false;
        return crear_segmento(pid, id_segmento, tamanio);
    }

    return false;
}

bool escribir_memoria(uint32_t pid, uint32_t direccion_logica, void* datos, uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_memoria);

    uint32_t direccion_fisica;
    if(!traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica))
    {
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    bool resultado = escribir_memoria_fisica(direccion_fisica, datos, tamanio);

    pthread_mutex_unlock(&mutex_memoria);

    return resultado;
}

bool leer_memoria(uint32_t pid, uint32_t direccion_logica, void* destino, uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_memoria);

    uint32_t direccion_fisica;
    if(!traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica))
    {
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    bool resultado = leer_memoria_fisica(direccion_fisica, destino, tamanio);

    pthread_mutex_unlock(&mutex_memoria);

    return resultado;
}