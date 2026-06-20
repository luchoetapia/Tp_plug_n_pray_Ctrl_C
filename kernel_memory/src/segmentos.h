#ifndef SEGMENTOS_KERNEL_MEMORY
#define SEGMENTOS_KERNEL_MEMORY

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>
#include <string.h>
#include <globales.h>
#include <utils/protocolo.h>
#include <contextos.h>
#include <memoria_fisica.h>
#include <utils/serializacion.h>

void crear_hueco(uint32_t inicio, uint32_t tamanio);
void eliminar_hueco(t_hueco *hueco);
void consolidar_huecos();
void ordenar_huecos_por_base();
bool hay_hueco_suficiente(uint32_t tamanio);
t_hueco* buscar_hueco_best_fit(uint32_t tamanio);
t_hueco* buscar_hueco_worst_fit(uint32_t tamanio);
bool crear_segmento(uint32_t pid, uint32_t id_segmento, uint32_t tamanio);
bool eliminar_segmento(uint32_t pid, uint32_t id_segmento);
bool traducir_direccion(uint32_t pid, uint32_t direccion_logica, uint32_t tamanio, uint32_t* direccion_fisica);
bool compactar_memoria();
void ordenar_segmentos_por_base();
bool mover_segmento(t_segmento_memoria* segmento, uint32_t nueva_base);
bool actualizar_base_segmento(t_segmento_memoria* segmento);

#endif //SEGMENTOS_KERNEL_MEMORY