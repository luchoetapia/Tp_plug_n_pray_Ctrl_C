#include "sleep.h"

t_queue* socket_disp;
sem_t sem_socket_disp;
pthread_mutex_t mutex_socket_disp = PTHREAD_MUTEX_INITIALIZER;
t_list* socket_ocup;
pthread_mutex_t mutex_socket_ocup = PTHREAD_MUTEX_INITIALIZER;

void iniciar_colas_io_sleep() {
    socket_disp = queue_create();
    socket_ocup = list_create();
    sem_init(&sem_socket_disp, 0, 0);

    logear_info("Se iniciaron las colas de sockets de io sleep");
}

void agregar_io_sleep(int* socket) {
    pthread_mutex_lock(&mutex_socket_disp);
    queue_push(socket_disp, socket);
    pthread_mutex_unlock(&mutex_socket_disp);

    sem_post(&sem_socket_disp);
    logear_info("Se agrego un nuevo IO SLEEP con socket %d", *socket);
}

void llamar_io_sleep(uint32_t pid, int time) {
    sem_wait(&sem_socket_disp);

    pthread_mutex_lock(&mutex_socket_disp);
    int* socket = queue_pop(socket_disp);
    pthread_mutex_unlock(&mutex_socket_disp);

    t_paquete* paquete = crear_paquete(OP_IO_SLEEP);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &time, sizeof(int));

    enviar_paquete(paquete, *socket);
    eliminar_paquete(paquete);

    pthread_mutex_lock(&mutex_socket_ocup);
    list_add(socket_ocup, socket);
    pthread_mutex_unlock(&mutex_socket_ocup);
}

void finalizar_io_sleep(int socket_io) {
    bool es_socket_buscado(void* elemento) {
        int* puntero_elem = (int*) elemento;
        return *puntero_elem == socket_io;
    }

    pthread_mutex_lock(&mutex_socket_ocup);
    int* socket_liberado = list_remove_by_condition(socket_ocup, es_socket_buscado);
    pthread_mutex_unlock(&mutex_socket_ocup);
    
    pthread_mutex_lock(&mutex_socket_disp);
    queue_push(socket_disp, socket_liberado);
    pthread_mutex_unlock(&mutex_socket_disp);

    sem_post(&sem_socket_disp);    pthread_mutex_lock(&sem_lista_mutex);

}
