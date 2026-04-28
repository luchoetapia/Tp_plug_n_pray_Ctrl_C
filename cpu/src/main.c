#include <utils/hello.h>
#include <./main.h>



typedef struct{
    int socket;
    t_log* logger;
}t_conexion;

typedef struct {
    char* ip;
    char* puerto;
    int socket;
} t_memory_stick_conn;

int finalizar = 1;

t_list* memory_sticks;




int main(int argc, char* argv[]) {
    t_config* config_inicial;
    t_log* logger;

    int conexion_kernel_scheduler ;
    int conexion_kernel_memory;  
    char* puerto_kernel_scheduler;
    char* puerto_kernel_memory;

    char* ip_kernel_memory;
    char* ip_kernel_scheduler;

    char* level_logger_str;
    char* level_str;

    t_log_level level_logger;

    config_inicial = iniciar_config();
    config_inicial = config_create("cpu.config");
    
    
    level_str = config_get_string_value(config_inicial,"LOG_LEVEL");
    level_logger_str=string_from_format("LOG_LEVEL_%s", level_str);
    level_logger=log_level_from_string(level_logger_str);
    logger = log_create("cpu.log","cpu",true,LOG_LEVEL_TRACE);
    //printf(level_logger);
    free(level_logger_str);

    
    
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

    while(finalizar==1){}


    pthread_join(hilo_kernel_memory,NULL);
    pthread_join(hilo_kernel_scheduler,NULL);


    
    log_destroy(logger);

    saludar("cpu");
    return 0;
}




t_log* iniciar_logger(void)
{
	t_log* nuevo_logger ;

	return nuevo_logger;
}

t_config* iniciar_config(void)
{
	t_config* nuevo_config;

	return nuevo_config;
}





void identificarse_con_servidor(int socket, t_log* logger) {
    enviar_identificacion_modulo(socket, MODULO_CPU);

    // t_paquete* paquete = malloc(sizeof(t_paquete));
    // paquete->codigo_operacion = OP_IDENTIFICACION_MODULO;
    
    // t_modulo mi_nombre_modulo = MODULO_CPU;
    // paquete->size = sizeof(t_modulo);
    // paquete->stream = malloc(paquete->size);
    
    // memcpy(paquete->stream, &mi_nombre_modulo, paquete->size);
    
    // void* a_enviar = malloc(paquete->size + sizeof(int) * 2);
    // int offset = 0;

    // memcpy(a_enviar + offset, &(paquete->codigo_operacion), sizeof(int));
    // offset += sizeof(int);
    // memcpy(a_enviar + offset, &(paquete->size), sizeof(int));
    // offset += sizeof(int);
    // memcpy(a_enviar + offset, paquete->stream, paquete->size);

    // send(socket, a_enviar, paquete->size + sizeof(int) * 2, 0);

    log_info(logger, "Enviada la identificacion al socket %d", socket);

    // free(a_enviar);
    // free(paquete->stream);
    // free(paquete);
}



void* gestionar_kernel_memory(void* args){

t_conexion* args_kernel_memory = (t_conexion*)args;
int socket_kernel_memory= args_kernel_memory->socket;

log_info(args_kernel_memory->logger,"Hilo de Kernel Memory Iniciado %d",args_kernel_memory->socket);




while (1) {
        int cod_op = recibir_operacion(socket_kernel_memory);

        switch (cod_op) {
            case OP_NUEVO_MEMORY_STICK:
            int size_buffer;
                void* buffer = recibir_buffer(&size_buffer, socket_kernel_memory);
                int offset = 0;

                // --- Extraer IP ---
                int size_ip;
                memcpy(&size_ip, buffer + offset, sizeof(int));
                offset += sizeof(int);

                char* ip_stick = malloc(size_ip);
                memcpy(ip_stick, buffer + offset, size_ip);
                offset += size_ip;

                // --- Extraer Puerto ---
                int size_puerto;
                memcpy(&size_puerto, buffer + offset, sizeof(int));
                offset += sizeof(int);

                char* puerto_stick = malloc(size_puerto);
                memcpy(puerto_stick, buffer + offset, size_puerto);
                
                // --- Conexión ---
                int socket_nuevo_stick = crear_conexion(ip_stick, puerto_stick);
                
                if(socket_nuevo_stick != -1) {
                    //log_info(config->logger, "Conexión exitosa a Memory Stick: %s:%s", ip_stick, puerto_stick);
                    enviar_identificacion_modulo(socket_nuevo_stick, MODULO_CPU);
                }
                free(ip_stick);
                free(puerto_stick);
                free(buffer);
                
                break;

            case -1:
                //log_error(config->logger, "Desconexión de Kernel Memory");
                return NULL;
        }
    }


free(args_kernel_memory);
return NULL;


}


void* gestionar_kernel_scheduler(void* args){

t_conexion* args_kernel_scheduler = (t_conexion*)args;
int socket_kernel_scheduler= args_kernel_scheduler->socket;


log_info(args_kernel_scheduler->logger,"Hilo de Kernel Scheduler Iniciado %d",args_kernel_scheduler->socket);


//logica de lo que va a hacer la cpu con el kernel Scheduler


free(args_kernel_scheduler);
return NULL;


}