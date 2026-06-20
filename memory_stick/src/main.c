#include <utils/hello.h>
#include <pthread.h>
#include "server.h"
#include "cliente.h"

void* espacio_memoria_real = NULL;
t_log* logger = NULL;
struct_config st_config;

int main(int argc, char* argv[]){
    saludar("memory_stick");

    char* archivo_config = argv[1];
    char* tamanio_string = argv[2];
    uint32_t tamanio = (uint32_t)strtoul(tamanio_string, NULL, 10);

    t_log* logger = log_create("stickLog.log", "STICK", true, LOG_LEVEL_INFO);
    struct_config st_config = leer_configuracion(logger);

    log_info(logger,"Archivo config: %s\n", archivo_config);
    log_info(logger,"tamaño: %s\n", tamanio_string);

    espacio_memoria_real = malloc(tamanio);

    if (espacio_memoria_real == NULL) {
        log_error(logger, "No se pudo reservar el malloc de la memoria.");
        return EXIT_FAILURE;
    }
    memset(espacio_memoria_real, 0, tamanio);
   
    int serverMS = init_server(logger, st_config.stick_port);
    if (serverMS == -1) return EXIT_FAILURE;
    
    
    t_config_io config = leer_configuracion_cliente(logger);

    log_info(logger, "IP KernelMemory: %s", config.ip_kernelMemory);
    log_info(logger, "Puerto KernelMemory: %s", config.puerto_kernelMemory);

    int conexion_kernel = init_cliente(logger, config.ip_kernelMemory, config.puerto_kernelMemory);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el kernel Memory");
    }

    //cliente envia identificacion
    enviar_identificacion_modulo(conexion_kernel, MODULO_MEMORY_STICK);
    log_info(logger, "Voy a enviar IP=%s PUERTO=%s", st_config.ip_stick, st_config.stick_port);
    enviar_info_memory_stick(conexion_kernel, st_config.ip_stick, st_config.stick_port, tamanio); 

    pthread_t thread_kernel;
    pthread_create(&thread_kernel, NULL, (void*)hilo_kernel_memory, (void*)(intptr_t)conexion_kernel);
    pthread_detach(thread_kernel);
    
    while (1) {
        log_info(logger, "a la espera de CPU'S");
        int cliente = establecer_conexion(logger, serverMS);
        if (cliente == -1) continue;
        
        
        // Crea un hilo por cada CPU conectada
        pthread_t thread_cpu;
        pthread_create(&thread_cpu, NULL, (void*)hilo_cliente_cpu, (void*)(intptr_t)cliente);
        pthread_detach(thread_cpu);
    }
    free(espacio_memoria_real);
    return 0;
}
