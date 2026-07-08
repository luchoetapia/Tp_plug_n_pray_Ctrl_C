#include <manejo_cliente.h>

void* reconocer_cliente(void* arg) {
    int* conexion = (int*) arg;
    int socket = *conexion;
    
    free(conexion);

    int cod_op = recibir_operacion(socket);

    switch (cod_op) {
        case OP_IDENTIFICACION_MODULO :
            validar_modulo(socket);
            break;
        
        default:
            break;
        }
    
    return NULL;
}


void validar_modulo(int socket) {

    char* id_cpu = NULL;
    t_modulo modulo = recibir_identificacion_cpu(socket, &id_cpu);

    switch (modulo) {
        case MODULO_IO:
            hilo_io(socket);
            break;

        case MODULO_CPU:
            hilo_cpu(socket, id_cpu);
            break;

        default:
            break;
    }

    free(id_cpu);
}