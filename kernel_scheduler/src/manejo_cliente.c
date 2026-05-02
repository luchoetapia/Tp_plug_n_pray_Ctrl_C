#include <manejo_cliente.h>

void* reconocer_cliente(void* arg) {
    int* conexion = (int*) arg;
    int cod_op = recibir_operacion(*conexion);

    switch (cod_op) {
        case OP_IDENTIFICACION_MODULO :
            validar_modulo(conexion);
            break;
        
        default:
            break;
        }
    
    return NULL;
}


void validar_modulo(int* conexion) {

    t_modulo modulo = recibir_modulo(*conexion);
    pthread_t thread;

    switch (modulo) {
        case MODULO_IO:
            pthread_create(&thread, NULL, (void*) hilo_io, conexion);
            pthread_detach(thread);

            agregar_io_nuevo(*conexion);
            break;

        
        case MODULO_CPU:
            pthread_create(&thread, NULL, (void*) hilo_cpu, conexion);
            pthread_detach(thread);

            agregar_cpu_nuevo(*conexion);
            pasar_a_exec();
            break;
        
        
        default:
            break;
    }
}