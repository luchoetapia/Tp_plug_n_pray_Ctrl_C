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
                        
                // Lo metemos en la "conexión" (la cola)
                pthread_mutex_lock(&mutex_resp_memoria);
                queue_push(cola_respuestas_memoria, p_respuesta);
                pthread_mutex_unlock(&mutex_resp_memoria);
                        
                // Le avisamos al planificador que tiene un mensaje
                sem_post(&sem_resp_memoria);
                break;
            }

            case OP_LEER_DIRECCION: {
                int size;
                void* buffer = recibir_buffer(&size, socket_ker_mem);

                if (buffer == NULL) break;;

                char* msg = malloc(size);
                memcpy(&msg, buffer, size);
                
                recibir_mensaje_out(msg);
                free(msg);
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
