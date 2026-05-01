#include "conexiones.h"

void identificarse_con_servidor(int socket, t_log* logger) {
    enviar_identificacion_modulo(socket,MODULO_CPU);
   
    log_info(logger, "Enviada la identificacion al socket %d", socket);

}


void* gestionar_memory_stick(void* args){



t_memory_stick_conexion* args_stick = (t_memory_stick_conexion*)args;
int socket_stick= args_stick->socket;


log_info(args_stick->logger,"Hilo de Memory Stick iniciado %d",args_stick->socket);


//logica de lo que va a hacer la cpu con el stick

free(args_stick);
return NULL;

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


                pthread_t hilo_memory_stick ;
                t_memory_stick_conexion* args_memory_stick =  malloc(sizeof(t_memory_stick_conexion));
                args_memory_stick->socket=socket_nuevo_stick;
                args_memory_stick->ip=ip_stick;
                args_memory_stick->puerto=puerto_stick;
                args_memory_stick->logger=args_kernel_memory->logger;

                pthread_create(&hilo_memory_stick,NULL,gestionar_memory_stick,args_memory_stick);
                
                if(socket_nuevo_stick != -1) {
                    log_info(args_kernel_memory->logger, "Conexión exitosa a Memory Stick: %s:%s", ip_stick, puerto_stick);
                    enviar_identificacion_modulo(socket_nuevo_stick, MODULO_CPU);
                }
                free(ip_stick);
                free(puerto_stick);
                free(buffer);
                
                break;

            case -1:
                log_warning(args_kernel_memory->logger, "Operación desconocida del Kernel Memory: %d", cod_op);
                log_error(args_kernel_memory->logger, "Desconexión de Kernel Memory");
                return NULL;
        }
    }


free(args_kernel_memory);
return NULL;


}









void* gestionar_kernel_scheduler(void* args){

t_conexion* args_kernel_scheduler = (t_conexion*)args;
int socket_kernel_scheduler= args_kernel_scheduler->socket;
t_log* logger_k_s = args_kernel_scheduler->logger;


log_info(args_kernel_scheduler->logger,"Hilo de Kernel Scheduler Iniciado %d",args_kernel_scheduler->socket);


while (1)
{
    int cod_op = recibir_operacion(socket_kernel_scheduler);

    switch (cod_op)
    {
    case OP_ENVIAR_PID:

            
            char pid_a_ejecutar=recibir_string(socket_kernel_scheduler);
            log_info(logger_k_s, "Recibido PID %d para ejecutar", pid_a_ejecutar);

        
        break;
    
    default:
        log_warning(logger_k_s, "Operación desconocida del Scheduler: %d", cod_op);
        break;
    }



}






free(args_kernel_scheduler);
return NULL;


}
