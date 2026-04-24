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
            case OP_CREAR_PROCESO:
                char* path = recibir_string(socket_ker_mem);
                logear_info("Recibido pedido para crear proceso: %s", path);

                if (path == NULL) {
                    logear_error("Error al recibir el path del proceso a crear");
                    break;
                }

                guardar_en_new(path);
                free(path);

                break;
            }

            default: {
                logear_error("Operacion desconocida recibida del kernel memory");
                break;
            }
        }
    }

    return;
}


void guardar_en_new(char* path) {
    // Implementar la logica para guardar el proceso en la cola de new
    return;
}