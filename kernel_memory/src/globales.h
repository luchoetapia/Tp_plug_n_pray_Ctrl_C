#ifndef GLOBALES_KERNEL_MEMORY
#define GLOBALES_KERNEL_MEMORY

#include <commons/log.h>
#include <commons/collections/list.h>
#include <pthread.h>

typedef struct {
    int pid;
    t_list* instrucciones;
} t_programa;


extern t_list* programas;
extern t_log *logger;
extern t_list *clientes_conectados;
extern pthread_mutex_t mutex_clientes;
extern pthread_mutex_t mutex_programas;


#endif //GLOBALES_KERNEL_MEMORY