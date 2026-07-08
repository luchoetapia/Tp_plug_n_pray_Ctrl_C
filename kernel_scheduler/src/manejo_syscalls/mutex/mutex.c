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
    nuevo_mutex -> valor = 1;
    nuevo_mutex -> cola_espera = queue_create();
    pthread_mutex_init(&(nuevo_mutex->sem_mutex), NULL);
    nuevo_mutex -> prioridad_original = 0;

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
    t_pcb* pcb = obtener_por_pid(pid);

    if (pcb == NULL) {
        logear_error("MUTEX %s: no se encontro el proceso %u", nombre, pid);
        pthread_mutex_unlock(&(mutex -> sem_mutex));
        return;
    }

    if(mutex -> valor == 1) {
        mutex -> valor = 0;
        mutex -> pid_actual = pid;
        mutex -> prioridad_original = pcb -> prioridad;

        logear_info("## (%d) Toma el Mutex %s", pid, nombre);
        paso_mutex(socket_cpu);
    }

    else {
        uint32_t* pid_a_guardar = malloc(sizeof(uint32_t));
        *pid_a_guardar = pid;
        queue_push(mutex -> cola_espera, pid_a_guardar);
        logear_info("## (%d) se bloquea por el Mutex %s", pid, nombre);

        t_pcb* pcb_holder = obtener_por_pid(mutex -> pid_actual);
        if (pcb_holder != NULL && pcb -> prioridad < pcb_holder -> prioridad) {
            herencia_prioridades(mutex, pcb);
        }
        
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
        cambiar_prioridad(mutex -> pid_actual, mutex -> prioridad_original);

        mutex -> valor = 1;
        mutex -> pid_actual = 0;         // solo es valido con valor == 0; el mutex queda libre
        mutex -> prioridad_original = 0;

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

    t_pcb* pcb = obtener_por_pid(*pid_siguiente);

    if (pcb == NULL) {
        // El proceso en espera ya no existe (fue finalizado): se descarta y se
        // intenta con el proximo de la cola.
        logear_error("MUTEX %s: el proceso %u en espera ya no existe, se saltea", mutex -> nombre, *pid_siguiente);
        free(pid_siguiente);
        siguiente(mutex);
        return;
    }

    mutex -> valor = 0;
    mutex -> pid_actual = *pid_siguiente;
    mutex -> prioridad_original = pcb -> prioridad;

    //Buscar el pcb con la prioridad mas alta (menor valor numerico)
    t_pcb* pcb_mas_alta = NULL;
    for (int i = 0; i < list_size(mutex -> cola_espera -> elements); i++) {
        uint32_t* pid_en_espera = list_get(mutex -> cola_espera -> elements, i);
        t_pcb* pcb_en_espera = obtener_por_pid(*pid_en_espera);

        if (pcb_en_espera != NULL && (pcb_mas_alta == NULL || pcb_en_espera -> prioridad < pcb_mas_alta -> prioridad))
            pcb_mas_alta = pcb_en_espera;
    }

    if (pcb_mas_alta != NULL && pcb_mas_alta -> prioridad < pcb -> prioridad) {
        herencia_prioridades(mutex, pcb_mas_alta);
    }

    block_a_ready(*pid_siguiente);
    logear_info("## (%d) Toma el Mutex %s", *pid_siguiente, mutex -> nombre);

    free(pid_siguiente); // se libera el uint32_t* que se habia malloqueado en bloquear_mutex
}

void paso_mutex(int socket_cpu) {
    t_paquete* paquete = crear_paquete(OP_PASO_MUTEX);

    enviar_a_cpu(paquete, socket_cpu);
}

void mutex_bloqueado(int socket_cpu, uint32_t pid) {
    desalojo_por_socket(&socket_cpu);
    exec_a_block(pid);
}

void herencia_prioridades(mutex_t* mutex, t_pcb* pcb_bloqueada) {
    cambiar_prioridad(mutex -> pid_actual, pcb_bloqueada -> prioridad);
    aplicar_herencia_prioridad(mutex -> pid_actual, pcb_bloqueada -> prioridad);
}