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
                memcpy(&tipo, buffer + sizeof(int), sizeof(tipo_io));
                free(buffer);

                info -> tipo = tipo;

                if (tipo == IO_SLEEP) agregar_io_sleep(&socket_io);
                else if (tipo == IO_STDIN) agregar_io_stdin(&socket_io);
                else if (tipo == IO_STDOUT) agregar_io_stdout(&socket_io);
                else logear_error("No se conoce el tipo de io que se conecto. Tipo recibido: %d", tipo);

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
    int desplazamiento = 0;
    int tamanio;
    void* buffer = recibir_buffer(&size, socket);

    // Formato: [pid] y, sólo para STDIN, [contenido] (cada campo con su prefijo de tamaño).
    uint32_t pid;
    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(&pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    if (info -> tipo == IO_SLEEP)
        finalizar_io_sleep(socket);

    else if (info -> tipo == IO_STDOUT)
        finalizar_io_stdout(socket);

    else if (info -> tipo == IO_STDIN){
        memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);
        char* msg = malloc(tamanio);
        memcpy(msg, buffer + desplazamiento, tamanio);

        finalizar_io_stdin(pid, socket, msg);
    }

    free(buffer);
    block_a_ready(pid);

    return NULL;
}
