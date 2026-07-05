#include <manejo_syscalls/manejo_io/stdout.h>

t_queue* socket_stdout_disp;
sem_t sem_socket_stdout_disp;
pthread_mutex_t mutex_socket_stdout_disp = PTHREAD_MUTEX_INITIALIZER;
t_list* socket_stdout_ocup;
pthread_mutex_t mutex_socket_stdout_ocup = PTHREAD_MUTEX_INITIALIZER;

char* msg_a_imprimir;
pthread_mutex_t mutex_pedir_mensaje = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_mensaje;

void iniciar_colas_io_stdout() {
    socket_stdout_disp = queue_create();
    socket_stdout_ocup = list_create();
    sem_init(&sem_socket_stdout_disp, 0, 0);
    sem_init(&sem_mensaje, 0, 0);

    logear_info("Se iniciaron las colas de sockets de io stdout");
}

void agregar_io_stdout(int* socket) {
    pthread_mutex_lock(&mutex_socket_stdout_disp);
    queue_push(socket_stdout_disp, socket);
    pthread_mutex_unlock(&mutex_socket_stdout_disp);

    sem_post(&sem_socket_stdout_disp);
    logear_info("Se agrego un nuevo IO STDOUT con socket %d", *socket);
}

void solicitar_msg_km(uint32_t pid, int size, uint32_t direccion_logica) {
    // Enviar a KM los datos guardados en memoria
    // Verifica si no hay una solicitud de mensaje pendiente para no pisarse
    pthread_mutex_lock(&mutex_pedir_mensaje);
    pedir_output_io(pid, size, direccion_logica);
}

void recibir_msg_a_imprimir(char* msg) {
    msg_a_imprimir = msg;

    // Avisa que ya llego el mensaje de KM
    sem_post(&sem_mensaje);
}

void llamar_io_stdout(uint32_t pid, int size, uint32_t direccion_logica) {
    solicitar_msg_km(pid, size, direccion_logica);

    // Espera a que llegue el mensaje de KM y una IO este disponible
    sem_wait(&sem_mensaje);
    sem_wait(&sem_socket_stdout_disp);

    pthread_mutex_lock(&mutex_socket_stdout_disp);
    int* socket = queue_pop(socket_stdout_disp);
    pthread_mutex_unlock(&mutex_socket_stdout_disp);

    // Marcar el socket como ocupado para que finalizar_io_stdout pueda devolverlo.
    pthread_mutex_lock(&mutex_socket_stdout_ocup);
    list_add(socket_stdout_ocup, socket);
    pthread_mutex_unlock(&mutex_socket_stdout_ocup);

    t_paquete* paquete = crear_paquete(OP_IO_STDOUT);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, msg_a_imprimir, strlen(msg_a_imprimir) + 1);

    enviar_paquete(paquete, *socket);

    // Habilita que se solicite y reciba un nuevo mensaje
    pthread_mutex_unlock(&mutex_pedir_mensaje);

    eliminar_paquete(paquete);
    free(msg_a_imprimir);
    msg_a_imprimir = NULL;
}

void finalizar_io_stdout(int socket_io) {
    bool es_socket_buscado(void* elemento) {
        int* puntero_elem = (int*) elemento;
        return *puntero_elem == socket_io;
    }

    pthread_mutex_lock(&mutex_socket_stdout_ocup);
    int* socket = list_remove_by_condition(socket_stdout_ocup, es_socket_buscado);
    pthread_mutex_unlock(&mutex_socket_stdout_ocup);

    pthread_mutex_lock(&mutex_socket_stdout_disp);
    queue_push(socket_stdout_disp, socket);
    pthread_mutex_unlock(&mutex_socket_stdout_disp);

    // Avisa que hay una IO disponible
    sem_post(&sem_socket_stdout_disp);
}
