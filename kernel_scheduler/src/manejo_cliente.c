#include <manejo_cliente.h>

void reconocer_cliente(void* arg) {
    int* conexion = (int*) arg;
    int cod_op = recibir_operacion(*conexion);

    switch (cod_op) {
        case OP_IDENTIFICACION_MODULO :
            validar_modulo(conexion);
            break;
        
        default:
            break;
        }
}


void validar_modulo(int* conexion) {
    t_modulo modulo = recibir_modulo(*conexion);

    switch (modulo) {
        case MODULO_IO:
            pthread_t thread;

            pthread_create(&thread, NULL, (void*) hilo_io, conexion);
            pthread_detach(thread);

            break;

        
        case MODULO_CPU:
            pthread_t thread;

            pthread_create(&thread, NULL, (void*) hilo_cpu, conexion);
            pthread_detach(thread);

            break;
        
        
        default:
            break;
    }
}