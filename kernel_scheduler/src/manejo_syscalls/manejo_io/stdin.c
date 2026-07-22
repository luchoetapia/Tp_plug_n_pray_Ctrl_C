#include "manejo_syscalls/manejo_io/stdin.h"

t_queue* socket_stdin_disp;
sem_t sem_socket_stdin_disp;
pthread_mutex_t mutex_socket_stdin_disp = PTHREAD_MUTEX_INITIALIZER;
t_list* socket_stdin_ocup;
pthread_mutex_t mutex_socket_stdin_ocup = PTHREAD_MUTEX_INITIALIZER;

void iniciar_colas_io_stdin() {
    socket_stdin_disp = queue_create();
    socket_stdin_ocup = list_create();
    sem_init(&sem_socket_stdin_disp, 0, 0);

    logear_info("Se iniciaron las colas de sockets de io stdin");
}

void agregar_io_stdin(int* socket) {
    pthread_mutex_lock(&mutex_socket_stdin_disp);
    queue_push(socket_stdin_disp, socket);
    pthread_mutex_unlock(&mutex_socket_stdin_disp);

    sem_post(&sem_socket_stdin_disp);
    logear_info("Se agrego un nuevo IO STDIN con socket %d", *socket);
}

void llamar_io_stdin(uint32_t pid, int size, uint32_t direccion_logica) {
    sem_wait(&sem_socket_stdin_disp);

    pthread_mutex_lock(&mutex_socket_stdin_disp);
    int* socket = queue_pop(socket_stdin_disp);
    pthread_mutex_unlock(&mutex_socket_stdin_disp);

    t_io_ocupada* info_io = malloc(sizeof(t_io_ocupada));
    info_io -> socket = socket;
    info_io -> size = size;
    info_io -> direccion_logica = direccion_logica;

    t_paquete* paquete = crear_paquete(OP_IO_STDIN);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &size, sizeof(int));

    enviar_paquete(paquete, *socket);
    eliminar_paquete(paquete);

    pthread_mutex_lock(&mutex_socket_stdin_ocup);
    list_add(socket_stdin_ocup, info_io);
    pthread_mutex_unlock(&mutex_socket_stdin_ocup);
}

void finalizar_io_stdin(uint32_t pid, int socket_io, char* msg) {
    bool es_socket_buscado(void* elemento) {
        t_io_ocupada* puntero_elem = (t_io_ocupada*) elemento;
        int* socket = puntero_elem -> socket;
        return *socket == socket_io;
    }

    pthread_mutex_lock(&mutex_socket_stdin_ocup);
    t_io_ocupada* info_io = list_remove_by_condition(socket_stdin_ocup, es_socket_buscado);
    pthread_mutex_unlock(&mutex_socket_stdin_ocup);

    pthread_mutex_lock(&mutex_socket_stdin_disp);
    queue_push(socket_stdin_disp, info_io -> socket);
    pthread_mutex_unlock(&mutex_socket_stdin_disp);

    sem_post(&sem_socket_stdin_disp);
    int size = info_io -> size;
    uint32_t direccion_logica = info_io -> direccion_logica;
    free(info_io);

    // El write al KM se ordena respecto de la des-suspension: fin_io_stdin toma
    // posesion de msg y lo escribe con el proceso ya en memoria principal.
    fin_io_stdin(pid, size, direccion_logica, msg);
}