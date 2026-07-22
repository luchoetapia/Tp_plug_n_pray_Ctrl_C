#include <./main.h>
#include "configuracion.h"
#include <utils/hello.h>


int finalizar = 1 ;
char* id_cpu = "0";
uint32_t pid = 0;
pthread_mutex_t mutex_ejecucion;
pthread_mutex_t mutex_memory_sticks;
pthread_cond_t  cond_tam_inicializado;
uint32_t tam_max_segmento = 0;
t_contexto_ejecucion* contexto_actual = NULL;
int conexion_kernel_scheduler=-1; 

t_list* memory_sticks= NULL;

int conexion_kernel_memory=-1;

bool proceso_en_ejecucion = false;
bool hay_interrupcion = false;
t_motivo_desalojo motivo_interrupcion;


int main(int argc, char* argv[]) {
    char* puerto_kernel_scheduler;
    char* puerto_kernel_memory;

    char* ip_kernel_memory;
    char* ip_kernel_scheduler;

    // Segundo argumento: identificador de la CPU (para logs y handshake con sticks).
    if (argc > 2) id_cpu = strdup(argv[2]);

    config_inicial = iniciar_config();

    logger = iniciar_logger();
    memory_sticks=list_create();
    inicializar_diccionarios();
    pthread_mutex_init(&mutex_ejecucion, NULL);
    pthread_mutex_init(&mutex_memory_sticks, NULL);
    pthread_cond_init(&cond_tam_inicializado, NULL);
 
    puerto_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S");
    ip_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S_IP");
    
    puerto_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M");
    ip_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M_IP");

    conexion_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);
    
    if(conexion_kernel_memory == -1)
    {
        log_error(logger,"Fallo la conexion con Kernel Memory") ;   
    }


    conexion_kernel_scheduler = crear_conexion(ip_kernel_scheduler,puerto_kernel_scheduler);
    
    if(conexion_kernel_scheduler == -1)
    {
        log_error(logger,"Fallo la conexion con Kernel Scheduler");    
    }

    log_info(logger, "IP Kernel Scheduler %s", ip_kernel_scheduler);
    log_info(logger, "Puerto Kernel Scheduler %s", puerto_kernel_scheduler);
    
    log_info(logger, "IP Kernel Memory %s", ip_kernel_memory);
    log_info(logger, "Puerto Kernel Memory %s", puerto_kernel_memory);


    identificarse_con_servidor(conexion_kernel_memory,logger);
    identificarse_con_servidor(conexion_kernel_scheduler,logger);

    pthread_t hilo_kernel_memory , hilo_kernel_scheduler;
    t_log*  logger_memory=  malloc(sizeof(t_log));
    logger_memory=logger;
  

    pthread_create(&hilo_kernel_memory,NULL,gestionar_kernel_memory,logger_memory);


    t_log*  logger_scheduler=  malloc(sizeof(t_log));
    logger_scheduler=logger;
    
    pthread_create(&hilo_kernel_scheduler,NULL,gestionar_kernel_scheduler,logger_scheduler);

    pthread_join(hilo_kernel_memory,NULL);
    pthread_join(hilo_kernel_scheduler,NULL);
    pthread_mutex_destroy(&mutex_ejecucion);
    pthread_mutex_destroy(&mutex_memory_sticks);
    pthread_cond_destroy(&cond_tam_inicializado);

    log_destroy(logger);

    saludar("cpu");
    return 0;
}













