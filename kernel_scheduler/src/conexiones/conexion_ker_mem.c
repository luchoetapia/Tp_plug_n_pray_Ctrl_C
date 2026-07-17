#include "conexiones/conexion_ker_mem.h"

int socket_ker_mem;

pthread_mutex_t mutex_envio_ker_mem = PTHREAD_MUTEX_INITIALIZER;

// Envia un paquete al Kernel Memory de forma atomica respecto de otros hilos.
// Solo cubre la ESCRITURA: las respuestas se leen en el unico hilo_ker_mem, asi
// que no hay que sostener el lock durante los sem_wait (evita deadlocks).
void enviar_a_ker_mem(t_paquete* paquete) {
    pthread_mutex_lock(&mutex_envio_ker_mem);
    enviar_paquete(paquete, socket_ker_mem);
    pthread_mutex_unlock(&mutex_envio_ker_mem);
    eliminar_paquete(paquete);
}

int* respuesta_creacion;
pthread_mutex_t mutex_crear_proceso = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_res_creacion;

// Semaforos syscalls memorias
sem_t sem_mem_alloc;
sem_t sem_mem_free;

// Serializa MEM_ALLOC: ahora lo llaman varios hilos (syscall y reintentos al
// liberarse memoria) y el par sem + bool global no admite pedidos concurrentes.
pthread_mutex_t mutex_mem_alloc = PTHREAD_MUTEX_INITIALIZER;
bool respuesta_alloc_exito;

// Mediano plazo
pthread_mutex_t mutex_dessuspension = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_dessuspension;
bool respuesta_dessuspension;

// Escritura de STDIN: se hace sincronica (esperamos el ack del KM) para que el
// input este en memoria ANTES de que el proceso pueda ejecutar; si no, una CPU
// podria leer la direccion con el dato viejo.
pthread_mutex_t mutex_io_stdin = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_io_stdin;


void guardar_socket_ker_mem(int socket) {
    socket_ker_mem = socket;
    sem_init(&sem_res_creacion, 0, 0);
    sem_init(&sem_mem_alloc, 0, 0);
    sem_init(&sem_mem_free, 0, 0);
    sem_init(&sem_dessuspension, 0, 0);
    sem_init(&sem_io_stdin, 0, 0);
}

void guardar_respuesta_creacion(int* res) {
    respuesta_creacion = res;
    sem_post(&sem_res_creacion);
}

bool solicitar_creacion_a_ker_mem(uint32_t pid, char* path) {
    pthread_mutex_lock(&mutex_crear_proceso);

    t_paquete* paquete = crear_paquete(OP_CREAR_PROCESO);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, path, strlen(path) + 1);

    enviar_a_ker_mem(paquete);

    logear_info("Se envio a KM la solicitud de creacion del proceso %d", pid);

    sem_wait(&sem_res_creacion);
    int res = *respuesta_creacion;
    free(respuesta_creacion);

    pthread_mutex_unlock(&mutex_crear_proceso);
    if (res == 1) return true;
    else return false;
}

void finalizar_proceso(uint32_t pid) {
    t_paquete* paquete = crear_paquete(OP_FINALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    enviar_a_ker_mem(paquete);
}

// Escribe el input de STDIN en memoria y ESPERA el ack del KM. Solo debe
// llamarse con el proceso ya en memoria principal (des-suspendido).
void escribir_input_io(uint32_t pid, int size, uint32_t direccion_logica, char* msg) {
    pthread_mutex_lock(&mutex_io_stdin);

    t_paquete* paquete = crear_paquete(OP_IO_STDIN);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &size, sizeof(int));
    agregar_a_paquete(paquete, &direccion_logica, sizeof(uint32_t));
    agregar_a_paquete(paquete, msg, strlen(msg) + 1);
    enviar_a_ker_mem(paquete);

    sem_wait(&sem_io_stdin);
    pthread_mutex_unlock(&mutex_io_stdin);
}

// La invoca hilo_ker_mem cuando el KM confirma la escritura del STDIN.
void respuesta_io_stdin() { sem_post(&sem_io_stdin); }

void pedir_output_io(uint32_t pid, int size, uint32_t direccion_logica) {
    t_paquete* paquete = crear_paquete(OP_IO_STDOUT);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &size, sizeof(int));
    agregar_a_paquete(paquete, &direccion_logica, sizeof(uint32_t));

    enviar_a_ker_mem(paquete);
}

bool solicitar_mem_alloc(uint32_t pid, uint32_t id_segmento, int size) {
    pthread_mutex_lock(&mutex_mem_alloc);

    t_paquete* paquete = crear_paquete(OP_MEM_ALLOC);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &id_segmento, sizeof(uint32_t));
    agregar_a_paquete(paquete, &size, sizeof(int));

    enviar_a_ker_mem(paquete);

    // Espera que llegue una respuesta para seguir
    sem_wait(&sem_mem_alloc);
    bool exito = respuesta_alloc_exito;

    pthread_mutex_unlock(&mutex_mem_alloc);
    return exito;
}

void solicitar_mem_free(uint32_t pid, uint32_t id_segmento) {
    t_paquete* paquete = crear_paquete(OP_MEM_FREE);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &id_segmento, sizeof(uint32_t));

    enviar_a_ker_mem(paquete);

    // Espera que llegue una respuesta para seguir
    sem_wait(&sem_mem_free);
}

// Libera el semaforo cuando la memoria responde
void respuesta_mem_alloc(bool exito) { respuesta_alloc_exito = exito; sem_post(&sem_mem_alloc); }
void respuesta_mem_free() { sem_post(&sem_mem_free); }

// MEDIANO PLAZO

// Suspension: avisa al Kernel Memory que mueva los segmentos del Proceso al SWAP.
void notificar_suspension_a_ker_mem(uint32_t pid) {
    t_paquete* paquete = crear_paquete(OP_SUSPENDER_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    enviar_a_ker_mem(paquete);
}

// Des-suspension: le pide al Kernel Memory re-crear todos los segmentos desde el SWAP
bool solicitar_dessuspension_a_ker_mem(uint32_t pid) {
    pthread_mutex_lock(&mutex_dessuspension);

    t_paquete* paquete = crear_paquete(OP_DESSUSPENDER_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    enviar_a_ker_mem(paquete);

    sem_wait(&sem_dessuspension);
    bool res = respuesta_dessuspension;

    pthread_mutex_unlock(&mutex_dessuspension);
    return res;
}

// La invoca el hilo que atiende al Kernel Memory cuando llega la respuesta.
void guardar_respuesta_dessuspension(bool entro) {
    respuesta_dessuspension = entro;
    sem_post(&sem_dessuspension);
}

void notificar_fin_proceso(uint32_t pid) {
    t_paquete* paquete = crear_paquete(OP_FINALIZAR_PROCESO);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    enviar_a_ker_mem(paquete);
}
