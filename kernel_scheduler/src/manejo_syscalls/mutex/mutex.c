#include "manejo_syscalls/mutex/mutex.h"

t_list* lista_mutex;
pthread_mutex_t sem_lista_mutex = PTHREAD_MUTEX_INITIALIZER;

void inicializar_lista_mutex() {
    lista_mutex = list_create();
}

void crear_mutex(char* nombre) {
    logear_info("Entro a crear mutex");
    mutex_t* nuevo_mutex = malloc(sizeof(mutex_t));

    nuevo_mutex -> nombre = strdup(nombre);
    logear_info("guardo el nombre");
    nuevo_mutex -> valor = 1;
    logear_info("guardo el valor");
    nuevo_mutex -> cola_espera = queue_create();
    logear_info("creo la cola de espera");
    pthread_mutex_init(&(nuevo_mutex->sem_mutex), NULL);
    logear_info("inicio el semaforo");

    pthread_mutex_lock(&sem_lista_mutex);
    list_add(lista_mutex, nuevo_mutex);
    pthread_mutex_unlock(&sem_lista_mutex);

    logear_info("Se creo un nuevo mutex con nombre %s", nombre);
}

void bloquear_mutex(uint32_t pid, int socket_cpu, char* nombre) {
    bool es_mutex_buscado(void* elemento) {
        return strcmp( ((mutex_t*)elemento) -> nombre, nombre ) == 0;
    }

    pthread_mutex_lock(&sem_lista_mutex);
    mutex_t* mutex = list_find(lista_mutex, es_mutex_buscado);
    pthread_mutex_unlock(&sem_lista_mutex);

    if (mutex == NULL) {
        logear_error("No se pudo encontrar el mutex %s", nombre);
        return;
    }

    pthread_mutex_lock(&(mutex -> sem_mutex));
    
    if(mutex -> valor == 1) {
        mutex -> valor = 0;
        mutex -> pid_actual = pid;
        logear_info("## (%d) Toma el Mutex %s", pid, nombre);

        paso_mutex(socket_cpu);
    }

    else {
        uint32_t* pid_a_guardar = malloc(sizeof(uint32_t));
        *pid_a_guardar = pid;
        queue_push(mutex -> cola_espera, pid_a_guardar);
        logear_info("## (%d) se bloquea por el Mutex %s", pid, nombre);
        
        desalojo_por_socket(&socket_cpu);
        exec_a_block(pid);
        ready_a_exec();
    }

    pthread_mutex_unlock(&(mutex -> sem_mutex));
}

void liberar_mutex(uint32_t pid, char* nombre) {
    bool es_mutex_buscado(void* elemento) {
        return strcmp( ((mutex_t*)elemento) -> nombre, nombre ) == 0;
    }

    pthread_mutex_lock(&sem_lista_mutex);
    mutex_t* mutex = list_find(lista_mutex, es_mutex_buscado);
    pthread_mutex_unlock(&sem_lista_mutex);

    if (mutex == NULL) {
        logear_error("No se pudo encontrar el mutex %s", nombre);
        return;
    }

    pthread_mutex_lock(&(mutex -> sem_mutex));

    if (mutex -> valor == 0 && mutex->pid_actual == pid) {
        mutex -> valor = 1;

        logear_info("## (%d) Libera el Mutex %s", pid, nombre);
        siguiente(mutex);
    }

    else 
        logear_error("Se intento liberar el mutex %s que no esta bloqueado", nombre);

    pthread_mutex_unlock(&(mutex -> sem_mutex));
}

void siguiente(mutex_t* mutex) {
    if (queue_is_empty(mutex -> cola_espera)) return;
    uint32_t* pid_siguiente = queue_pop(mutex -> cola_espera);

    mutex -> valor = 0;
    mutex -> pid_actual = *pid_siguiente;

    block_a_ready(*pid_siguiente);
    logear_info("## (%d) Toma el Mutex %s", *pid_siguiente, mutex -> nombre);
}

void paso_mutex(int socket_cpu) {
    t_paquete* paquete = crear_paquete(OP_PASO_MUTEX);

    enviar_a_cpu(paquete, socket_cpu);
}

void mutex_bloqueado(int socket_cpu, uint32_t pid) {
    desalojo_por_socket(&socket_cpu);
    exec_a_block(pid);
}