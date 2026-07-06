#include "conexiones/conexiones_cpu.h"

t_queue* cpus_disponibles;
t_queue* cpus_ocupados;
sem_t sem_cpus_disp;
sem_t sem_cpus_ocup;
pthread_mutex_t mutex_cpus_disp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cpus_ocup = PTHREAD_MUTEX_INITIALIZER;

// Mapea cada PID en ejecucion al socket de la CPU que lo esta corriendo.
// El socket se guarda como entero embebido en el puntero (sin malloc), por lo
// que reescribir la misma clave en un nuevo despacho no genera leaks. Como los
// PID son monotonicos y solo se consulta a procesos que estan en cola_exec,
// las entradas viejas nunca se consultan.
static t_dictionary* socket_por_pid;
static pthread_mutex_t mutex_socket_por_pid = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_envio_cpu = PTHREAD_MUTEX_INITIALIZER;

// Envia un paquete a una CPU de forma atomica respecto de otros hilos del scheduler.
void enviar_a_cpu(t_paquete* paquete, int socket) {
    pthread_mutex_lock(&mutex_envio_cpu);
    enviar_paquete(paquete, socket);
    pthread_mutex_unlock(&mutex_envio_cpu);
    eliminar_paquete(paquete);
}

void iniciar_conexiones_cpu() {
    cpus_disponibles = queue_create();
    cpus_ocupados = queue_create();
    socket_por_pid = dictionary_create();
    sem_init(&sem_cpus_disp, 0, 0);
    sem_init(&sem_cpus_ocup, 0, 0);

    logear_info("Se iniciaron las colas de conexiones de cpu");
}

static void registrar_pid_en_cpu(uint32_t pid, int socket) {
    char* clave = string_itoa(pid);
    pthread_mutex_lock(&mutex_socket_por_pid);
    dictionary_put(socket_por_pid, clave, (void*)(intptr_t) socket);
    pthread_mutex_unlock(&mutex_socket_por_pid);
    free(clave);
}

static int socket_de_pid(uint32_t pid) {
    char* clave = string_itoa(pid);
    pthread_mutex_lock(&mutex_socket_por_pid);
    int socket = dictionary_has_key(socket_por_pid, clave)
                     ? (int)(intptr_t) dictionary_get(socket_por_pid, clave)
                     : -1;
    pthread_mutex_unlock(&mutex_socket_por_pid);
    free(clave);
    return socket;
}

void agregar_cpu_nuevo(int* socket) {
    pthread_mutex_lock(&mutex_cpus_disp);
    queue_push(cpus_disponibles, socket);
    pthread_mutex_unlock(&mutex_cpus_disp);
    sem_post(&sem_cpus_disp);
    
    logear_info("Se guardo la nueva cpu %d en cpus disponibles", socket);
}

bool hay_cpu_disponible() {
    return queue_size(cpus_disponibles) > 0;
}

void enviar_proceso_a_cpu(uint32_t pid, int quantum) {
    sem_wait(&sem_cpus_disp);

    pthread_mutex_lock(&mutex_cpus_disp);
    int* socket = queue_pop(cpus_disponibles);
    pthread_mutex_unlock(&mutex_cpus_disp);

    if (socket == NULL) {
        logear_error("No se pudo obtener una CPU disponible para PID %u", pid);
        return;
    }

    registrar_pid_en_cpu(pid, *socket);

    logear_info("Enviando PID %u (quantum %d) a CPU fd %d", pid, quantum, *socket);
    pthread_mutex_lock(&mutex_envio_cpu);
    enviar_proceso_a_ejecutar(*socket, pid, quantum);
    pthread_mutex_unlock(&mutex_envio_cpu);

    pthread_mutex_lock(&mutex_cpus_ocup);
    queue_push(cpus_ocupados, socket);
    pthread_mutex_unlock(&mutex_cpus_ocup);

    logear_info("Se ocupo la CPU %d", *socket);
}

void liberar_cpu(int* socket) {
    bool es_socket_buscado(void* elemento) {
        return *((int*)elemento) == *socket;
    }

    pthread_mutex_lock(&mutex_cpus_ocup);
    int* socket_encontrado = list_remove_by_condition(cpus_ocupados -> elements, es_socket_buscado);
    pthread_mutex_unlock(&mutex_cpus_ocup);

    if (socket_encontrado != NULL) {
        pthread_mutex_lock(&mutex_cpus_disp);
        queue_push(cpus_disponibles, socket_encontrado);
        pthread_mutex_unlock(&mutex_cpus_disp);

        sem_post(&sem_cpus_disp);
        logear_info("Se desalojo la CPU %d", *socket_encontrado);
    }
}

void desalojo_por_socket(int* socket) {
    liberar_cpu(socket);

    t_paquete* paquete = crear_paquete(OP_INTERRUPCION);
    enviar_a_cpu(paquete, *socket);
}

// Interrumpe a la CPU que esta ejecutando el PID indicado (desalojo por cola
// mas prioritaria). La CPU debera devolver el PID interrumpido al scheduler.
void interrumpir_cpu_de_pid(uint32_t pid) {
    int socket = socket_de_pid(pid);

    if (socket == -1) {
        logear_error("No se encontro la CPU que ejecuta el PID %u para interrumpir", pid);
        return;
    }

    pthread_mutex_lock(&mutex_envio_cpu);
    enviar_interrupcion(socket, pid);
    pthread_mutex_unlock(&mutex_envio_cpu);
    logear_info("Se envio interrupcion por cola mas prioritaria a la CPU %d (PID %u)", socket, pid);
}

void manejo_compactacion_cpu() {
    pthread_mutex_lock(&mutex_cpus_ocup);
    pthread_mutex_lock(&mutex_cpus_disp);

    while (!queue_is_empty(cpus_ocupados)) {
        int* socket = queue_pop(cpus_ocupados);

        t_paquete* paquete = crear_paquete(OP_INTERRUPCION);
        enviar_a_cpu(paquete, *socket);

        queue_push(cpus_disponibles, socket);
        sem_post(&sem_cpus_disp);
    }

    pthread_mutex_unlock(&mutex_cpus_disp);
    pthread_mutex_unlock(&mutex_cpus_ocup);
}

int cant_cpus_disponibles() {
    return queue_size(cpus_disponibles);
}