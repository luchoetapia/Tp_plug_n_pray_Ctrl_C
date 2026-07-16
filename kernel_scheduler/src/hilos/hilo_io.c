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
            free(info);
            return;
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
                // Leemos y parseamos el buffer ACA: el socket lo lee un solo hilo.
                // Si lo hiciera fin_io en paralelo, competiria con el recibir_operacion
                // del proximo ciclo del while y desincronizaria el stream (segfault).
                int size;
                int desplazamiento = 0;
                int tamanio;
                void* buffer = recibir_buffer(&size, socket_io);

                if (buffer == NULL) {
                    logear_error("Se desconectó el módulo IO al recibir OP_IO_FIN del socket %d", socket_io);
                    break;
                }

                // Cada OP_IO_FIN lleva sus datos ya parseados a su propio hilo.
                info_io* arg = malloc(sizeof(info_io));
                arg -> socket = socket_io;
                arg -> tipo = info -> tipo;
                arg -> msg = NULL;

                // Formato: [pid] y, sólo para STDIN, [contenido] (cada campo con su prefijo de tamaño).
                memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
                desplazamiento += sizeof(int);
                memcpy(&(arg -> pid), buffer + desplazamiento, tamanio);
                desplazamiento += tamanio;

                if (info -> tipo == IO_STDIN) {
                    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
                    desplazamiento += sizeof(int);
                    arg -> msg = malloc(tamanio);
                    memcpy(arg -> msg, buffer + desplazamiento, tamanio);
                }

                free(buffer);

                pthread_t pthread;
                pthread_create(&pthread, NULL, fin_io, arg);
                pthread_detach(pthread);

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
    uint32_t pid = info -> pid;

    if (info -> tipo == IO_SLEEP) {
        finalizar_io_sleep(socket);
        block_a_ready(pid);
    }

    else if (info -> tipo == IO_STDOUT) {
        finalizar_io_stdout(socket);
        block_a_ready(pid);
    }

    else if (info -> tipo == IO_STDIN) {
        // finalizar_io_stdin toma posesion de msg y hace la transicion a READY
        // (con el write ordenado respecto de la des-suspension).
        finalizar_io_stdin(pid, socket, info -> msg);
        info -> msg = NULL;
    }

    free(info -> msg);
    free(info);
    return NULL;
}
