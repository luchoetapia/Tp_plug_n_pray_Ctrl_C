#ifndef GLOBALES_KERNEL_MEMORY
#define GLOBALES_KERNEL_MEMORY

#include <commons/log.h>
#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>
#include <utils/protocolo.h>


typedef struct {
    char* puerto;
    char* log_level;
    char* segment_max_size;
    char* allocation_strategy;
    char* instruction_delay;
    char* compaction_delay;
    char* scripts_basepath;
} t_config_kernel_memory;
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
    uint32_t base;
    uint32_t tamanio;
} t_hueco;

typedef struct {
    int socket;
    uint32_t tamanio;
    uint32_t inicio_global;
} t_memory_stick;

typedef struct {
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t base;
    uint32_t tamanio;
} t_segmento_memoria;

extern t_list* programas;
extern pthread_mutex_t mutex_programas;

extern t_log *logger;

extern t_list *clientes_conectados;
extern pthread_mutex_t mutex_clientes;

extern t_config_kernel_memory *config_kmemory;

extern char *memoria_global;
extern int memoria_total;
extern int memoria_usada;
extern pthread_mutex_t mutex_memoria;

extern t_list* contextos;
extern pthread_mutex_t mutex_contextos;
extern pthread_mutex_t mutex_tabla_segmentos;

extern t_list* memory_sticks;
extern pthread_mutex_t mutex_m_sticks;
extern uint32_t tope_global_m_sticks;

extern t_list* huecos;
extern pthread_mutex_t mutex_huecos;

extern t_list* segmentos_memoria;
extern pthread_mutex_t mutex_segmentos;


#endif //GLOBALES_KERNEL_MEMORY