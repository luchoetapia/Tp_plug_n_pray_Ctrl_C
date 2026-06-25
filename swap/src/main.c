#include <stdlib.h>
#include <utils/hello.h>
#include "cliente.h"
#include "swap.h"

t_log* logger = NULL;

int main(int argc, char* argv[]) {
    // Logger temporal para poder loguear la lectura de configuracion.
    logger = log_create("swap.log", "SWAP", true, LOG_LEVEL_INFO);
    t_config_swap config = leer_configuracion(logger);

    // Recreamos el logger con el nivel definido por configuracion.
    log_destroy(logger);
    logger = log_create("swap.log", "SWAP", true, log_level_from_string(config.log_level));

    log_info(logger, "IP KernelMemory: %s", config.ip_kernelMemory);
    log_info(logger, "Puerto KernelMemory: %s", config.puerto_kernelMemory);

    if (!inicializar_archivo_swap(config.swap_file_path, config.swap_file_size, config.block_size)) {
        log_error(logger, "No se pudo inicializar el archivo de SWAP");
        return EXIT_FAILURE;
    }

    int conexion_kernel = init_cliente(logger, config.ip_kernelMemory, config.puerto_kernelMemory);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el Kernel Memory");
        return EXIT_FAILURE;
    }

    enviar_identificacion_modulo(conexion_kernel, MODULO_SWAP);
    log_info(logger, "## Conectado a Kernel Memory");

    // Al iniciar, informamos al Kernel Memory el tamaño de bloque y el total.
    enviar_swap_info(conexion_kernel, swap_block_size, swap_file_size);

    atender_kernel_memory(conexion_kernel);

    if (archivo_swap != NULL) fclose(archivo_swap);
    free(config.log_level);
    free(config.swap_file_path);
    free(config.ip_kernelMemory);
    free(config.puerto_kernelMemory);
    log_destroy(logger);

    return EXIT_SUCCESS;
}
