#include <hilos/hilo_io.h>

// Este archivos y estas funciones son para probar los hilos
void* hilo_io(void* arg) {
    logear_info("Entro al hilo de io");
    return NULL;
}


// FUNCIONES PARA USAR IO 

/*
void solicitar_io_sleep(int socket_io, int tiempo_ms) {
    t_paquete* paquete = crear_paquete(OP_IO);
    agregar_a_paquete(paquete, &tiempo_ms, sizeof(int));
    enviar_paquete(paquete, socket_io);
    eliminar_paquete(paquete);
}

void solicitar_io_stdout(int socket_io, char* mensaje) {
    t_paquete* paquete = crear_paquete(OP_IO);
    agregar_a_paquete(paquete, mensaje, strlen(mensaje) + 1);
    enviar_paquete(paquete, socket_io);
    eliminar_paquete(paquete);
}

void solicitar_io_stdin(int socket_io, int bytes) {
    t_paquete* paquete = crear_paquete(OP_IO);
    agregar_a_paquete(paquete, &bytes, sizeof(int));
    enviar_paquete(paquete, socket_io);
    eliminar_paquete(paquete);
}
*/
