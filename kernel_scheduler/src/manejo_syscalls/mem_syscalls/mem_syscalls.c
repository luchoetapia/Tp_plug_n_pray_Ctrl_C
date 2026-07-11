#include "manejo_syscalls/mem_syscalls/mem_syscalls.h"
#include "conexiones/conexiones_cpu.h"

bool ejecutar_mem_alloc(uint32_t pid, uint32_t id_segmento, int size, int socket_cpu) {
    // Esta funcion queda bloqueada hasta que reciba respuesta de la memoria
    bool exito = solicitar_mem_alloc(pid, id_segmento, size);

    // Solo se continua el Proceso en su CPU si el segmento se creo.
    if (exito) {
        t_paquete* paquete = crear_paquete(OP_MEM_ALLOC);
        enviar_a_cpu(paquete, socket_cpu);
    }

    return exito;
}

void ejecutar_mem_free(uint32_t pid, uint32_t id_segmento, int socket_cpu) {
    // Esta funcion queda bloqueada hasta que reciba respuesta de la memoria
    solicitar_mem_free(pid, id_segmento);

    t_paquete* paquete = crear_paquete(OP_MEM_FREE);
    enviar_a_cpu(paquete, socket_cpu);
}