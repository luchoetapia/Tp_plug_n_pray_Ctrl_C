#include "manejo_syscalls/mutex/mutex.h"

t_list* lista_mutex;
pthread_mutex_t sem_lista_mutex = PTHREAD_MUTEX_INITIALIZER;

void inicializar_lista_mutex() {
    lista_mutex = list_create();
}

void crear_mutex(char* nombre) {
    mutex_t* nuevo_mutex = malloc(sizeof(mutex_t));

    nuevo_mutex -> nombre = nombre;
    nuevo_mutex -> valor = 1;
    nuevo_mutex -> cola_espera = queue_create();
    pthread_mutex_init(&(nuevo_mutex->sem_mutex), NULL);

    pthread_mutex_lock(&sem_lista_mutex);
    list_add(lista_mutex, nuevo_mutex);
    pthread_mutex_unlock(&sem_lista_mutex);

    logear_info("Se creo un nuevo mutex con nombre %s", nombre);
}

void bloquear_mutex(uint32_t pid, char* nombre) {
    bool es_mutex_buscado(void* elemento) {
        return strcmp( ((mutex_t*)elemento) -> nombre, nombre ) == 0;
    }

    pthread_mutex_lock(&sem_lista_mutex);
    mutex_t* mutex =list_find(lista_mutex, es_mutex_buscado);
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
    }

    else {
        queue_push(mutex -> cola_espera, &pid);
    }

    pthread_mutex_unlock(&(mutex -> sem_mutex));
}

void siguiente(mutex_t* mutex) {
    if (queue_is_empty(mutex -> cola_espera)) return;
    uint32_t* pid_siguiente = queue_pop(mutex -> cola_espera);

    mutex -> valor = 0;
    mutex -> pid_actual = *pid_siguiente;
}

