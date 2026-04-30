#include "procesos.h"
#include "hilos/hilo_ker_mem.h"
uint32_t contador_pid = 0; 
t_queue* cola_new;
t_queue* cola_ready;
t_queue* cola_exec;
t_queue* cola_block;
t_queue* cola_exit;

pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;

sem_t sem_procesos_en_new;
sem_t sem_procesos_en_ready;

t_pcb* crear_pcb(char* path, uint32_t prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));

    pcb->pid = contador_pid++;
    pcb->estado = NEW;
    pcb->path = strdup(path);
    pcb->prioridad = prioridad;

    pcb->registros_cpu.PC = 0; 
    pcb->registros_cpu.AX = 0; 
    pcb->registros_cpu.BX = 0; 
    pcb->registros_cpu.CX = 0; 
    pcb->registros_cpu.DX = 0; 
    pcb->registros_cpu.EAX = 0; 
    pcb->registros_cpu.EBX = 0; 
    pcb->registros_cpu.ECX = 0; 
    pcb->registros_cpu.EDX = 0; 
    pcb->registros_cpu.SI = 0; 
    pcb->registros_cpu.DI = 0; 

    logear_info("PCB creado con PID %d para el proceso %s", pcb->pid, pcb->path);
    return pcb;
}

void inicializar_colas() {
    cola_new = queue_create();
    cola_ready = queue_create();
    cola_exec = queue_create();
    cola_block = queue_create();
    cola_exit = queue_create();

    sem_init(&sem_procesos_en_new, 0, 0);
    sem_init(&sem_procesos_en_ready, 0, 0);

    logear_info("Colas de procesos inicializadas");
}

// Esta función es la que va a ejecutar el hilo del planificador a largo plazo
// void* planificador_largo_plazo(void* args) {
//     while(1) {
//         sem_wait(&sem_procesos_en_new);
// 
//         pthread_mutex_lock(&mutex_new);
//         t_pcb* pcb = queue_pop(cola_new);
//         pthread_mutex_unlock(&mutex_new);
// 
//         logear_info( "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
// 
//         pcb->estado = READY;
// 
//         pthread_mutex_lock(&mutex_ready);
//         queue_push(cola_ready, pcb);
//         pthread_mutex_unlock(&mutex_ready);
// 
//         sem_post(&sem_procesos_en_ready);
//     }
//     
//     return NULL;
// }


void new_to_ready(int socket_ker_mem) {
    while(1) {
        sem_wait(&sem_procesos_en_new);
        logear_info("## Un proceso en NEW está listo para pasar a READY");

        t_pcb* pcb = queue_pop(cola_new);
        enviar_crear_proceso(socket_ker_mem, pcb->pid, pcb->path);
        logear_info("## (%d) Solicitud de asignación de memoria para el proceso %s enviada al kernel memory", pcb->pid, pcb->path);
        // int asignacion_exitosa = recibir_respuesta_memoria(socket_ker_mem);
        // if(asignacion_exitosa == 1) {
        // } else {
            // logear_info("## (%d) No se pudo asignar memoria para el proceso %s. El proceso será descartado.", pcb->pid, pcb->path);
            // free(pcb->path);
            // free(pcb);
        // }
    }
}