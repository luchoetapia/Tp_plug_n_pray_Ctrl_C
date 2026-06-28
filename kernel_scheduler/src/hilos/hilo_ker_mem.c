#include "hilo_ker_mem.h"

void* lanzar_dessuspension(void* arg) {
    (void) arg;
    intentar_dessuspension();
    return NULL;
}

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

            case OP_MEM_DISPONIBLE: {
                recibir_buffer_dummy(socket_ker_mem);

                pthread_t pthread;
                pthread_create(&pthread, NULL, lanzar_dessuspension, NULL);
                pthread_detach(pthread);
                break;
            }

            case OP_DESSUSPENDER_PROCESO: {
                int entro = recibir_respuesta_memoria(socket_ker_mem);
                guardar_respuesta_dessuspension(entro == 1);
                break;
            }

            case OP_IO_STDOUT: {
                pthread_t pthread;
                pthread_create(&pthread, NULL, recibir_mensaje_stdout, &socket_ker_mem);
                pthread_detach(pthread);
                break;
            }

            case OP_MEM_ALLOC: {
                respuesta_mem_alloc();
                break;
            }

            case OP_MEM_FREE: {
                respuesta_mem_free();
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

void* recibir_mensaje_stdout(void* arg) {
    int* socket = (int*) arg;
    char* msg = recibir_string(*socket);

    recibir_msg_a_imprimir(msg);
    return NULL;
}
