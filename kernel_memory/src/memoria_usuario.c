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

void crear_hueco(uint32_t inicio, uint32_t tamanio)
{
    t_hueco* hueco = malloc(sizeof(t_hueco));

    hueco->base = inicio;
    hueco->tamanio = tamanio;

    pthread_mutex_lock(&mutex_huecos);
    list_add(huecos, hueco);
    pthread_mutex_unlock(&mutex_huecos);
}