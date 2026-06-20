#include "mmu.h"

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