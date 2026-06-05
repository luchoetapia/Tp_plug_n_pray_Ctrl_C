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
                int respuesta = recibir_respuesta_memoria(socket_ker_mem);
                        
                int* p_respuesta = malloc(sizeof(int));
                *p_respuesta = respuesta;
                        
                guardar_respuesta_creacion(p_respuesta);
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
