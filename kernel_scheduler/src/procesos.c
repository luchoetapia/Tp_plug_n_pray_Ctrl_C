#include "procesos.h"
#include "hilos/hilo_ker_mem.h"
#include "./procesos.h"

uint32_t contador_pid = 0; 
t_queue* cola_new;
t_queue* cola_ready;
t_queue* cola_exec;
t_queue* cola_block;
t_queue* cola_exit;

pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_block = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exit = PTHREAD_MUTEX_INITIALIZER;

sem_t sem_procesos_en_new;
sem_t sem_procesos_en_ready;
sem_t sem_procesos_en_exec;
sem_t sem_procesos_en_block;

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
    sem_init(&sem_procesos_en_exec, 0, 0);
    sem_init(&sem_procesos_en_block, 0, 0);
    
    logear_info("Colas de procesos inicializadas");
}


void* new_to_ready(void* arg) {
    int socket_ker_mem = *(int*)arg;
    free(arg); 

    while(1) {
        sem_wait(&sem_procesos_en_new);
        logear_info("## Un proceso en NEW está listo para pasar a READY");

        pthread_mutex_lock(&mutex_new);
        t_pcb* pcb = queue_pop(cola_new);
        pthread_mutex_unlock(&mutex_new);

        if (pcb != NULL) {
            logear_info("Intentando enviar OP_CREAR_PROCESO por socket %d...", socket_ker_mem);
            enviar_crear_proceso(socket_ker_mem, pcb->pid, pcb->path);
            logear_info("## (%d) Solicitud enviada al KM", pcb->pid);
            
            sem_wait(&sem_resp_memoria);
            pthread_mutex_lock(&mutex_resp_memoria);
            int* p_respuesta = queue_pop(cola_respuestas_memoria);
            pthread_mutex_unlock(&mutex_resp_memoria);

            int asignacion_exitosa = *p_respuesta;
            free(p_respuesta); 

            if (asignacion_exitosa == 1) {
                pasar_a_ready(pcb);
            } else {
                logear_error("## (%d) No se pudo asignar memoria para el proceso.", pcb->pid);
            }
        }
    }
    return NULL;
}

void pasar_a_ready(t_pcb* pcb) {
    logear_info("## (%d) Pasa del estado NEW al estado READY", pcb->pid);

    pcb->estado = READY;

    pthread_mutex_lock(&mutex_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_ready);

    sem_post(&sem_procesos_en_ready);

    pasar_a_exec();
}

void pasar_a_exec() {
    if (queue_size(cola_ready) == 0) { return; }
    if (queue_size(cpus_disponibles) == 0) { return; }

    char* algoritmo = get_config("PLANIFICATION_ALGORITHM");
    t_pcb* pcb = malloc(sizeof(t_pcb));
    logear_info("El algoritomo es %s", algoritmo);
    
    pcb = fifo_proximo_proceso(cola_ready);

    pcb->estado = EXEC;
    int conexion_cpu = obtener_cpu_libre();

    int quantum;

    if (strcmp(algoritmo, "FIFO") == 0)
        quantum = -1;
    else if (strcmp(algoritmo, "RR") == 0)
        quantum = obtener_quantum();
    else {
        logear_info("Este algoritmo no existe");
        return;
    }
    
    if (quantum == 0)
        return;

    t_paquete* paquete = crear_paquete(OP_ENVIAR_PID);
    agregar_a_paquete(paquete, &(pcb->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &quantum, sizeof(int));
    enviar_paquete(paquete, conexion_cpu);

    logear_info("Se envio a ejecutar el proceso con pid %d en la CPU con conexion %d", pcb->pid, conexion_cpu);
}

int obtener_quantum() {
    char* config_quantum = get_config("RR_QUANTUM");

    if (!config_quantum) {
        logear_error("No se encontro el quantum en config");
        return 0;
    }

    int quantum = atoi(config_quantum);
    return quantum;
}

void pasar_de_exec_a_bloq(uint32_t pid) {
    bool es_pid_buscado(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }

    t_pcb* pcb = list_remove_by_condition(cola_exec->elements, es_pid_buscado);

    if (!pcb) {
        logear_error("No se encontro el pid %d en EXEC", pid);
        return;
    }

    sem_wait(&sem_procesos_en_exec);

    pcb -> estado = BLOCK;

    queue_push(cola_block, pcb);
    sem_post(&sem_procesos_en_block);

    logear_info("Se paso el proceso con PID %d de EXEC a BLOQ");
}

t_pcb* borrar_pcb_en_block(uint32_t pid) {
    t_pcb* pcb_encontrado = NULL; 
    
    pthread_mutex_lock(&mutex_block);
    
    int size_bloq = queue_size(cola_block);
    for (int i = 0; i < size_bloq; i++) {
        t_pcb* pcb_actual = list_get(cola_block->elements, i);
        if (pcb_actual->pid == pid) {
            pcb_encontrado = list_remove(cola_block->elements, i);
            break;
        }
    }
    
    pthread_mutex_unlock(&mutex_block);

    return pcb_encontrado; 
}