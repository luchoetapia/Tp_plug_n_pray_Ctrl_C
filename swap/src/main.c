#include <stdlib.h>
#include <utils/hello.h>
#include "cliente.h"

int main(int argc, char* argv[]) {
    saludar("swap");
    
    t_log* logger = log_create("swap.log", "SWAP", true, LOG_LEVEL_INFO);
    t_config_swap config = leer_configuracion(logger);
    
    log_info(logger, "IP KernelMemory: %s", config.ip_kernelMemory);
    log_info(logger, "Puerto KernelMemory: %s", config.puerto_kernelMemory);

    int conexion_kernel = init_cliente(logger, config.ip_kernelMemory, config.puerto_kernelMemory);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el Kernel Memory");
        return EXIT_FAILURE;
    }

    enviar_identificacion_modulo(conexion_kernel, MODULO_SWAP);

    esperar_mensajes_kernel_memory(conexion_kernel, logger);

    free(config.ip_kernelMemory);
    free(config.puerto_kernelMemory);
    log_destroy(logger);

    return EXIT_SUCCESS;
}