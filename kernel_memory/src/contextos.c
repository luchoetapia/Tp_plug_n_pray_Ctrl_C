#include <contextos.h>

static void destruir_contexto_recibido(t_contexto_ejecucion* contexto)
{
    if (contexto == NULL) {
        return;
    }

    if (contexto->tabla_segmentos != NULL) {
        list_destroy_and_destroy_elements(contexto->tabla_segmentos, free);
    }

    free(contexto);
}

t_contexto_ejecucion *buscar_contexto(uint32_t pid)
{
    bool _mismo_pid(void *elem)
    {
        return ((t_contexto_ejecucion *)elem)->pid == pid;
    }

    pthread_mutex_lock(&mutex_contextos);
    t_contexto_ejecucion *ctx = list_find(contextos, _mismo_pid);
    pthread_mutex_unlock(&mutex_contextos);

    return ctx;
}

void actualizar_contexto(t_contexto_ejecucion *nuevo)
{
    t_contexto_ejecucion *viejo = buscar_contexto(nuevo->pid);

    pthread_mutex_lock(&mutex_contextos);

    if (viejo != NULL)
    {
        viejo->registros = nuevo->registros;
        destruir_contexto_recibido(nuevo);
    }
    else
    {
        list_add(contextos, nuevo);
    }

    pthread_mutex_unlock(&mutex_contextos);
}

t_contexto_ejecucion *crear_contexto_inicial(uint32_t pid)
{
    t_contexto_ejecucion *contexto = malloc(sizeof(t_contexto_ejecucion));

    contexto->pid = pid;
    memset(&contexto->registros, 0, sizeof(t_registros_cpu));
    contexto->tabla_segmentos = list_create();

    return contexto;
}

void guardar_contexto(t_contexto_ejecucion *contexto)
{
    pthread_mutex_lock(&mutex_contextos);
    list_add(contextos, contexto);
    pthread_mutex_unlock(&mutex_contextos);
}