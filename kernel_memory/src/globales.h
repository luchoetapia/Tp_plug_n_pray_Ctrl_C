#ifndef GLOBALES_KERNEL_MEMORY
#define GLOBALES_KERNEL_MEMORY

#include <commons/log.h>
#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>
#include <utils/protocolo.h>

typedef struct {
    int socket;
    t_modulo modulo;
} t_cliente;

typedef struct {
    uint32_t pid;
    t_list* instrucciones;
    int tamanio_estimado;
} t_programa;

typedef struct {
    int id_segmento;
    uint32_t base;
    uint32_t limite;
} t_segmento;

typedef struct {
    uint32_t pid;
    t_list* segmentos;
} t_tabla_segmentos;

typedef struct {
    uint32_t base;
    uint32_t tamanio;
} t_hueco;

typedef struct {
    int socket;
    uint32_t tamanio;
    uint32_t inicio_global;
} t_memory_stick;


extern t_list* programas;
extern pthread_mutex_t mutex_programas;

extern t_log *logger;

extern t_list *clientes_conectados;
extern pthread_mutex_t mutex_clientes;

extern char *scripts_basepath;
extern char *puerto;
extern char *log_level_str;
extern char *segment_max_size;
extern char *allocation_strategy;
extern char *instruction_delay;
extern char *compaction_delay;

extern char *memoria_global;
extern int memoria_total;
extern int memoria_usada;
extern pthread_mutex_t mutex_memoria;

extern t_list* contextos;
extern pthread_mutex_t mutex_contextos;

extern t_list* memory_sticks;
extern pthread_mutex_t mutex_m_sticks;
extern uint32_t tope_global_m_sticks;


#endif //GLOBALES_KERNEL_MEMORY