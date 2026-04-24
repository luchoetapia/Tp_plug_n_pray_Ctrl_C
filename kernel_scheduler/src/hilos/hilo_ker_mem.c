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
            case OP_CREAR_PROCESO: {
                char* path = recibir_string(socket_ker_mem);
                logear_info("Recibido pedido para crear proceso: %s", path);

                if (path == NULL) {
                    logear_error("Error al recibir el path del proceso a crear");
                    break;
                }

                guardar_nuevo_en_new(path);
                free(path);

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


void guardar_nuevo_en_new(char* path) {
    t_pcb* nuevo_proceso = crear_pcb(path);

    if (nuevo_proceso == NULL) {
        logear_error("Error al crear el PCB del nuevo proceso");
        return;
    }

    pthread_mutex_lock(&mutex_new);
    queue_push(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_new);

    sem_post(&sem_procesos_en_new);

    logear_info("Nuevo proceso agregado a la cola de NEW: %s", path);
}