#include <hilos/hilo_io.h>

void hilo_io(int socket_io) {
    logear_info("Entro al hilo de io");
    
    while (1) {
        // Nos quedamos esperando la respuesta del módulo IO
        int cod_op = recibir_operacion(socket_io);
        
        if (cod_op == -1) {
            logear_error("Se desconectó el módulo IO del socket %d", socket_io);
            break;
        }

        switch (cod_op) {
            case OP_IO_FIN: {
                int size;
                void* buffer = recibir_buffer(&size, socket_io);
                
                uint32_t pid;
                memcpy(&pid, buffer, sizeof(uint32_t));
                free(buffer);

                int* socket = socket_io;
                pthread_t pthread;
                pthread_create(&pthread, NULL, (void*) finalizar_io_sleep, socket);

                break;
            }

            default:
                logear_error("Operación desconocida del módulo IO: %d", cod_op);
                break;
        }
    }
    
    return;
}
