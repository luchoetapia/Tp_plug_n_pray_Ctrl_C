#include <stdlib.h>
#include <string.h>
#include "manejo_io.h"

t_queue* cola_enviar_a_io;
pthread_mutex_t mutex_enviar_a_io;
bool cola_iniciada = false;
char* mensaje_out;
sem_t sem_mensaje_out;

void agregar_io_sleep(uint32_t pid, int sleep_time) {
    io_obj_t* obj = malloc(sizeof(io_obj_t));
    obj->type = "SLEEP";
    obj->pid = pid;
    obj->sleep_time = sleep_time;

    agregar_a_cola(obj);
}

void agregar_io_stdin(uint32_t pid, uint32_t direccion, uint32_t total_size) {
    io_obj_t* obj = malloc(sizeof(io_obj_t));
    obj->type = "STDIN";
    obj->pid = pid;
    obj->direccion = direccion;
    obj->total_size = total_size;

    agregar_a_cola(obj);
}

void agregar_io_stdout(uint32_t pid, uint32_t direccion, uint32_t total_size) {
    io_obj_t* obj = malloc(sizeof(io_obj_t));
    obj->type = "STDOUT";
    obj->pid = pid;
    obj->direccion = direccion;
    obj->total_size = total_size;

    agregar_a_cola(obj);
}

void agregar_a_cola(io_obj_t* obj) {
    if (!cola_iniciada) {
        cola_enviar_a_io = queue_create();
        pthread_mutex_init(&mutex_enviar_a_io, NULL);
        sem_init(&sem_mensaje_out, 0, 0);
        cola_iniciada = true;
    }

    pthread_mutex_lock(&mutex_enviar_a_io);
    queue_push(cola_enviar_a_io, obj);
    pthread_mutex_unlock(&mutex_enviar_a_io);

    enviar_a_io();
}

void enviar_a_io() {
    if (!hay_io_libre()) return;

    pthread_mutex_lock(&mutex_enviar_a_io);
    io_obj_t* obj = queue_pop(cola_enviar_a_io);
    pthread_mutex_unlock(&mutex_enviar_a_io);

    if (obj == NULL) return;

    int conexion_io = obtener_io_libre();
    t_paquete* paquete;

    if (strcmp(obj->type, "SLEEP") == 0) {
        paquete = crear_paquete(OP_IO_SLEEP);

        agregar_a_paquete(paquete, &obj->pid, sizeof(uint32_t));
        agregar_a_paquete(paquete, &obj->sleep_time, sizeof(int));
    }

    else if (strcmp(obj->type, "STDIN") == 0) {
        paquete = crear_paquete(OP_IO_STDIN);

        agregar_a_paquete(paquete, &obj->pid, sizeof(uint32_t));
        agregar_a_paquete(paquete, &obj->total_size, sizeof(uint32_t));
    }

    else if (strcmp(obj->type, "STDOUT") == 0) {
        paquete = crear_paquete(OP_LEER_DIRECCION);

        agregar_a_paquete(paquete, &obj->pid, sizeof(uint32_t));
        agregar_a_paquete(paquete, &obj->total_size, sizeof(uint32_t));

        enviar_paquete(paquete, socket_ker_mem);
        eliminar_paquete(paquete);

        sem_wait(&sem_mensaje_out);

        paquete = crear_paquete(OP_IO_STDOUT);
        int tamanio_msg = strlen(mensaje_out) + 1;
        
        agregar_a_paquete(paquete, &obj->pid, sizeof(uint32_t));
        agregar_a_paquete(paquete, mensaje_out, tamanio_msg);
    }

    else {
        logear_error("No existe el tipo de io %s", obj->type);
        free(obj);
        return;
    }

    enviar_paquete(paquete, conexion_io);
    eliminar_paquete(paquete);

    logear_info("El proceso %d se envio a IO con una operacion de tipo %s", obj->pid, obj->type);
    free(obj);
}

void recibir_mensaje_out(char* msg) {
    mensaje_out = msg;
    sem_post(&sem_mensaje_out);
}