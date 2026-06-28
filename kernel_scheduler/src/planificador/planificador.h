#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <semaphore.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>


#include "planificador/pcb.h"
#include "conexiones/conexion_ker_mem.h"
#include "conexiones/conexiones_cpu.h"
#include "utils.h"

// Colas y semaforos
// Largo plazo
extern t_queue* cola_new;
extern sem_t sem_new;
extern pthread_mutex_t mutex_new;

// Corto plazo
extern t_queue* cola_exec;
extern t_queue* cola_block;
extern sem_t sem_ready;
extern sem_t sem_exec;
extern sem_t sem_block;
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_block;

// Mediano plazo
extern t_queue* cola_block_susp;
extern t_queue* cola_block_ready;
extern sem_t sem_block_susp;
extern sem_t sem_block_ready;
extern pthread_mutex_t mutex_block_susp;
extern pthread_mutex_t mutex_block_ready;

// Corto plazo - Colas de READY (modelo unificado FIFO/RR/CMN)
extern t_list* colas_ready;          // lista de t_queue*, el indice es el nivel de prioridad (1 sola cola en FIFO/RR)
extern t_list* algoritmos_colas;     // lista de char*, algoritmo (FIFO/RR) de cada cola
// El acceso a colas_ready se protege con mutex_ready (declarado arriba).

void iniciar_colas_planificador();

// Colas de READY
bool es_algoritmo_cmn();
void agregar_a_ready(t_pcb* pcb);

// Largo plazo
uint32_t nuevo_proceso(char* path, uint32_t prioridad);
void new_a_ready();
void exec_a_exit(uint32_t pid);

// Corto plazo (Grado de multiprogramacion)
int obtener_quantum();
void ready_a_exec();
void exec_a_block(uint32_t pid);
void block_a_ready(uint32_t pid);
void exec_a_ready(uint32_t pid);

// Mediano plazo
// Al entrar un Proceso a BLOCK se arranca un timer; si sigue en BLOCK al
// vencer SUSPENSION_TIMEOUT se lo pasa a SUSP. BLOCK (BLOCK_SUSP).
void iniciar_timer_suspension(t_pcb* pcb);
int obtener_suspension_timeout();
// Recorre los Procesos en SUSP. READY (BLOCK_READY) por orden de prioridad
// (desempate por mayor tiempo suspendido) y los des-suspende mientras el
// Kernel Memory confirme que entran sin disparar compactacion.
void intentar_dessuspension();

// Funciones internas de las colas de ready
static void iniciar_colas_ready();
static int indice_de_cola(t_pcb* pcb);
static t_pcb* seleccionar_pcb_ready(int* quantum);
static int quantum_de_cola(int prioridad);
static bool desalojo_entre_colas_habilitado();
static void intentar_desalojo_por_prioridad(t_pcb* nuevo);
#endif
