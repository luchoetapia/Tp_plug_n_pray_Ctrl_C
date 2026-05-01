#include <utils/hello.h>
#include <./main.h>
#include "configuracion.h"


typedef struct{
    int socket;
    t_log* logger;
}t_conexion;

typedef struct {
    char* ip;
    char* puerto;
    int socket;
    t_log* logger;

} t_memory_stick_conexion;

int finalizar = 1;

t_list* memory_sticks;


int main(int argc, char* argv[]) {
    

    int conexion_kernel_scheduler ;
    int conexion_kernel_memory;  

    char* puerto_kernel_scheduler;
    char* puerto_kernel_memory;

    char* ip_kernel_memory;
    char* ip_kernel_scheduler;

    config_inicial = iniciar_config();

    logger = iniciar_logger();

    printf("holaaaaaaaaa");
 
    puerto_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S");
    ip_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S_IP");
    
    puerto_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M");
    ip_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M_IP");

    conexion_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);
    
    if(conexion_kernel_memory == -1)
    {
        log_error(logger,"Fallo la conexion con Kernel Memory") ;   
    }

    enviar_identificacion_modulo(conexion_kernel_memory, MODULO_CPU);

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
    t_conexion* args_memory =  malloc(sizeof(t_conexion));
    args_memory->socket=conexion_kernel_memory;
    args_memory->logger=logger;

    pthread_create(&hilo_kernel_memory,NULL,gestionar_kernel_memory,args_memory);


    t_conexion* args_scheduler= malloc(sizeof(t_conexion));
    args_scheduler->socket=conexion_kernel_scheduler;
    args_scheduler->logger=logger;
    
    pthread_create(&hilo_kernel_scheduler,NULL,gestionar_kernel_scheduler,args_scheduler);

    while(finalizar==1){

    }

    pthread_join(hilo_kernel_memory,NULL);
    pthread_join(hilo_kernel_scheduler,NULL);

    log_destroy(logger);

    saludar("cpu");
    return 0;
}













