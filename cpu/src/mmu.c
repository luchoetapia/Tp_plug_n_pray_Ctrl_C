#include "mmu.h"

#include "main.h"

static t_segmento* buscar_segmento_por_id(t_list* tabla_segmentos, uint32_t id_segmento)
{
    if (tabla_segmentos == NULL) {
        return NULL;
    }

    for (int i = 0; i < list_size(tabla_segmentos); i++) {
        t_segmento* segmento = list_get(tabla_segmentos, i);
        if (segmento != NULL && (uint32_t)segmento->id_segmento == id_segmento) {
            return segmento;
        }
    }

    return NULL;
}

t_direccion_segmentada mmu_traducir_direccion(uint32_t direccion_logica, uint32_t tam_max_segmento)
{
    t_direccion_segmentada direccion_segmentada;

    direccion_segmentada.numero_segmento = direccion_logica / tam_max_segmento;
    direccion_segmentada.desplazamiento = direccion_logica % tam_max_segmento;

    return direccion_segmentada;
}

bool mmu_validar_acceso(uint32_t desplazamiento, uint32_t tamanio_operacion, uint32_t tam_max_segmento)
{
    return desplazamiento + tamanio_operacion <= tam_max_segmento;
}

bool traducir_direccion(uint32_t dir_logica, uint32_t tamanio_operacion, uint32_t* dir_fisica)
{
    if (dir_fisica == NULL) {
        return false;
    }

    pthread_mutex_lock(&mutex_ejecucion);

    if (tam_max_segmento == 0 || contexto_actual == NULL) {
        pthread_mutex_unlock(&mutex_ejecucion);
        return false;
    }

    t_direccion_segmentada direccion = mmu_traducir_direccion(dir_logica, tam_max_segmento);

    t_segmento* segmento = buscar_segmento_por_id(contexto_actual->tabla_segmentos, direccion.numero_segmento);
    if (segmento == NULL) {
        pthread_mutex_unlock(&mutex_ejecucion);
        return false;
    }

    if ((uint64_t)direccion.desplazamiento + (uint64_t)tamanio_operacion > (uint64_t)segmento->limite) {
        pthread_mutex_unlock(&mutex_ejecucion);
        return false;
    }

    *dir_fisica = segmento->base + direccion.desplazamiento;

    pthread_mutex_unlock(&mutex_ejecucion);
    return true;
}
