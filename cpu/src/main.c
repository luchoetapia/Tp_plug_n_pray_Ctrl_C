#include <utils/hello.h>
#include <./main.h>


int main(int argc, char* argv[]) {
    t_config* config_inicial;
    t_log* logger;

    int conexion_kernel_scheduler ;
    int conexion_kernel_memory;  
    char* puerto_kernel_scheduler;
    char* puerto_kernel_memory;

    char* ip_kernel_memory;
    char* ip_kernel_scheduler;

    char* level_logger ;
    
    config_inicial = iniciar_config();
    logger= iniciar_logger();
    config_inicial = config_create("../cpu.config");
    level_logger=strcat("LOG_LEVEL_",config_get_string_value(config_inicial,"LOG_LEVEL"));
    logger = log_create("cpu.log","cpu",true,level_logger);

    puerto_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S");
    ip_kernel_scheduler = config_get_string_value(config_inicial,"KERNEL_S_IP");
    
    puerto_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M");
    ip_kernel_memory = config_get_string_value(config_inicial,"KERNEL_M_IP");

    conexion_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);
    
    if(conexion_kernel_memory == -1)
    {
        log_error(logger,"Fallo la conexion con Kernel Memory")    
    }

    conexion_kernel_scheduler = crear_conexion(ip_kernel_scheduler,puerto_kernel_scheduler);
    
    if(conexion_kernel_scheduler == -1)
    {
        log_error(logger,"Fallo la conexion con Kernel Scheduler")    
    }


    
    level_logger=strcat("LOG_LEVEL_",config_get_string_value(config_inicial,"LOG_LEVEL"));

    logger = log_create("cpu.log","cpu",true,level_logger);

    log_info(logger, "IP Kernel Scheduler %s", ip_kernel_scheduler);
    log_info(logger, "Puerto Kernel Scheduler %s", puerto_kernel_scheduler);
    
    log_info(logger, "IP Kernel Memory %s", ip_kernel_memory);
    log_info(logger, "Puerto Kernel Memory %s", puerto_kernel_memory);


    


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
