#include "hilo_ker_mem.h"

void* hilo_ker_mem(void* arg) {
    int socket_ker_mem = *(int*) arg;
    free(arg);

    logear_info("Hilo de kernel memory iniciado");

    while (1) {
        int codigo_operacion = recibir_operacion(socket_ker_mem);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del kernel memory");
            break;
        }

        switch (codigo_operacion) {
            case OP_MEM_RESPUESTA : {
                logear_info("Recibida respuesta de kernel memory para solicitud de asignación de memoria");
                int respuesta_ok = recibir_respuesta_memoria(socket_ker_mem);

                logear_info("Respuesta de kernel memory recibida: %d", respuesta_ok);
                if (respuesta_ok == 0) {
                    logear_info("Respuesta de memoria: OK (Hay espacio)");
                } else {
                    logear_info("Respuesta de memoria: ERROR (No hay espacio)");
                }
                
                break;
            }
            default: {
                logear_error("Operacion desconocida recibida del kernel memory");
                break;
            }
        }
    }

    return NULL;
}

int solicitar_asignacion_memoria(t_pcb* pcb) {
    // Simulamos una asignación exitosa por ahora
    return 1; // Retorna 1 si la asignación fue exitosa, 0 si no lo fue
}