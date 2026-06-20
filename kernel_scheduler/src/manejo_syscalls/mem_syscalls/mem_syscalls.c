#include "manejo_syscalls/mem_syscalls/mem_syscalls.h"

void ejecutar_mem_alloc(uint32_t pid, uint32_t id_segmento, int size, int socket_cpu) {
    // Esta funcion queda bloqueada hasta que reciba respuesta de la memoria
    solicitar_mem_alloc(pid, id_segmento, size); 

    t_paquete* paquete = crear_paquete(OP_MEM_ALLOC);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}

void ejecutar_mem_free(uint32_t pid, uint32_t id_segmento, int socket_cpu) {
    // Esta funcion queda bloqueada hasta que reciba respuesta de la memoria
    solicitar_mem_free(pid, id_segmento);

    t_paquete* paquete = crear_paquete(OP_MEM_FREE);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}