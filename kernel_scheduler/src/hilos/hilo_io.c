#include <hilos/hilo_io.h>

void hilo_io(int socket_io) {
    logear_info("Entro al hilo de io");

    info_io* info = malloc(sizeof(info_io));
    info -> socket = socket_io;
    
    while (1) {
        // Nos quedamos esperando la respuesta del módulo IO
        int cod_op = recibir_operacion(socket_io);
        
        if (cod_op == -1) {
            logear_error("Se desconectó el módulo IO del socket %d", socket_io);
            break;
        }

        switch (cod_op) {
            case OP_TIPO_IO: {
                // No va con un hilo porque hasta que no se reconozca y guarde el IO
                // no va a llegar otra operacion de ese IO
                int size;
                void* buffer = recibir_buffer(&size, socket_io);

                tipo_io tipo;
                memcpy(&tipo, buffer, sizeof(tipo_io));
                free(buffer);

                info -> tipo = tipo;

                if (tipo == IO_SLEEP) agregar_io_sleep(&socket_io);
                
                break;
            }

            case OP_IO_FIN: {
                pthread_t pthread;
                pthread_create(&pthread, NULL, (void*) fin_io, info);

                break;
            }

            default:
                logear_error("Operación desconocida del módulo IO: %d", cod_op);
                break;
        }
    }
    
    return;
}

void* fin_io(void* arg) {
    info_io* info = (info_io*)arg;
    int socket = info -> socket;

    int size;
    void* buffer = recibir_buffer(&size, socket);
    
    uint32_t pid;
    memcpy(&pid, buffer, sizeof(uint32_t));
    free(buffer);

    finalizar_io_sleep(socket);
    block_a_ready(pid);

    return NULL;
}
