#ifndef GLOBALES_KERNEL_MEMORY
#define GLOBALES_KERNEL_MEMORY

#include <commons/log.h>
#include <commons/collections/list.h>
#include <pthread.h>

extern t_log *logger;
extern t_list *clientes_conectados;
extern pthread_mutex_t mutex_clientes;


#endif //GLOBALES_KERNEL_MEMORY