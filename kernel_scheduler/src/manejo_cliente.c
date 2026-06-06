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

    t_modulo modulo = recibir_modulo(socket);

    switch (modulo) {
        case MODULO_IO:
            hilo_io(socket);
            break;
        
        case MODULO_CPU:
            hilo_cpu(socket);
            break;
        
        default:
            break;
    }
}