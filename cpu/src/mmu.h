#ifndef MMU_H_
#define MMU_H_

#include <stdbool.h>
#include <stdint.h>
#include <utils/protocolo.h>

typedef struct {
    uint32_t numero_segmento;
    uint32_t desplazamiento;
} t_direccion_segmentada;

t_direccion_segmentada mmu_traducir_direccion(uint32_t direccion_logica, uint32_t tam_max_segmento);
bool mmu_validar_acceso(uint32_t desplazamiento, uint32_t tamanio_operacion, uint32_t tam_max_segmento);
bool traducir_direccion(uint32_t dir_logica, uint32_t* dir_fisica);
bool validar_acceso_logico(uint32_t dir_logica, uint32_t tamanio_operacion);

#endif