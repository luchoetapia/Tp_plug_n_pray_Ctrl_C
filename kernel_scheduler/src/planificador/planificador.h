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

typedef struct t_exec_data {
    t_pcb* pcb;
    char* algoritmo;
} t_exec_data;

// Proceso que quedo esperando memoria porque su MEM_ALLOC no entro. Guarda los
// parametros para reintentar exactamente el mismo pedido al liberarse memoria.
typedef struct t_alloc_pendiente {
    t_pcb* pcb;
    uint32_t id_segmento;
    int size;
} t_alloc_pendiente;

extern t_list* esperando_memoria;
extern pthread_mutex_t mutex_esperando_memoria;

// Largo plazo
extern t_queue* cola_new;
extern pthread_mutex_t mutex_new;

// Corto plazo
extern t_queue* cola_exec;
extern t_queue* cola_block;
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_block;

extern int tiempo_quantum;


// Mediano plazo
extern t_queue* cola_block_susp;
extern t_queue* cola_block_ready;
extern pthread_mutex_t mutex_block_susp;
extern pthread_mutex_t mutex_block_ready;
extern pthread_mutex_t mutex_mediano_plazo;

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
void exec_a_exit(uint32_t pid, char* motivo);

// Memoria corrupta (se cayo un Memory Stick): finaliza todos los Procesos y el modulo.
void bsod();

// Corto plazo (Grado de multiprogramacion)
int obtener_quantum();
void ready_a_exec();
void exec_a_block(uint32_t pid);
void block_a_ready(uint32_t pid);
void fin_io_stdin(uint32_t pid, int size, uint32_t direccion_logica, char* msg);
void exec_a_ready(uint32_t pid);

// Falta de memoria en MEM_ALLOC
void bloquear_por_falta_memoria(uint32_t pid, uint32_t id_segmento, int size);
void reintentar_mem_alloc_pendientes();

// Mediano plazo
void iniciar_timer_suspension(t_pcb* pcb);
int obtener_suspension_timeout();
void intentar_dessuspension();
void* rutina_suspension(void* arg);
t_pcb* mejor_candidato_dessuspension(t_list* pendientes);

// Funciones internas de las colas de ready
void iniciar_colas_ready();
int indice_de_cola(t_pcb* pcb);
t_exec_data* seleccionar_pcb_ready();
bool desalojo_entre_colas_habilitado();
void intentar_desalojo_por_prioridad(t_pcb* nuevo);

// Herencia de prioridades: cambia la prioridad de un proceso y lo reubica en la
// cola de READY correcta (solo CMN). Se usa para heredar y para restaurar.
void aplicar_herencia_prioridad(uint32_t pid, uint32_t nueva_prioridad);

// Compactacion
void manejo_compactacion_planificador();
void fin_compactacion_planificador();

// Quantum
void* calcular_quantum(void* arg);
#endif
