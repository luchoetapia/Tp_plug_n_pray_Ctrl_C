#ifndef CONEXIONES_CPU
#define CONEXIONES_CPU

#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <stdint.h>
#include <semaphore.h>
#include <pthread.h>

#include "utils.h"
#include "utils/serializacion.h"
#include "utils/protocolo.h"

extern t_queue* cpus_disponibles;
extern t_queue* cpus_ocupados;
extern sem_t sem_cpus_disp;
extern sem_t sem_cpus_ocup;
extern pthread_mutex_t mutex_cpus_disp;
extern pthread_mutex_t mutex_cpus_ocup;

// Serializa TODO envio hacia un socket de CPU: durante la compactacion (u otros
// desalojos) el hilo que interrumpe a la CPU y el hilo de syscall que le responde
// escriben al mismo socket; sin esto los bytes se intercalan y la CPU lee opcodes
// basura (p.ej. "operacion 0").
extern pthread_mutex_t mutex_envio_cpu;
void enviar_a_cpu(t_paquete* paquete, int socket);

void iniciar_conexiones_cpu();
void agregar_cpu_nuevo(int* socket);
bool hay_cpu_disponible();
void enviar_proceso_a_cpu(uint32_t pid, int quantum);
void liberar_cpu(int* socket);
void desalojo_por_socket(int* socket);
void interrumpir_cpu_de_pid(uint32_t pid);
void manejo_compactacion_cpu();
int cant_cpus_disponibles();

#endif