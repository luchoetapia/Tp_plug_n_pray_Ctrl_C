#ifndef GLOBALES_KERNEL_MEMORY
#define GLOBALES_KERNEL_MEMORY

#include <commons/log.h>
#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>

typedef struct {
    uint32_t pid;
    t_list* instrucciones;
    int tamanio_estimado;
} t_programa;


extern t_list* programas;
extern t_log *logger;
extern t_list *clientes_conectados;
extern pthread_mutex_t mutex_clientes;
extern pthread_mutex_t mutex_programas;
extern char *scripts_basepath;
extern int memoria_total;
extern int memoria_usada;
extern pthread_mutex_t mutex_memoria;
extern t_list* contextos;
extern pthread_mutex_t mutex_contextos;


#endif //GLOBALES_KERNEL_MEMORY