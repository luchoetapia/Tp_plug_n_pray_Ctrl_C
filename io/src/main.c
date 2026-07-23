#include <utils/hello.h>
#include "cliente.h"

int main(int argc, char* argv[]) {
    saludar("io");

    char* archivo_config = argv[1];
    char* io_tipo = argv[2];

    t_log* logger = log_create("io.log", "IO", true, LOG_LEVEL_INFO);

    log_info(logger, "Argumentos: %d", argc);
    
    log_info(logger, "Archivo de configuracion: %s", archivo_config);
    log_info(logger, "Tipo io: %s", io_tipo);
   

    t_config_io st_config = leer_configuracion(logger, archivo_config);

    log_info(logger, "IP Kernel: %s", st_config.ip_kernel);
    log_info(logger, "Puerto Kernel: %s", st_config.puerto_kernel);

    int conexion_kernel = init_cliente(logger, st_config.ip_kernel, st_config.puerto_kernel);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el kernel");
    }

    tipo_io tipo = obtener_tipo_io(io_tipo, logger);
    enviar_identificacion_modulo(conexion_kernel, MODULO_IO);
    enviar_tipo_io(conexion_kernel, tipo);

    atender_io(conexion_kernel, logger, tipo);

    free(st_config.ip_kernel);
    free(st_config.puerto_kernel);
    log_destroy(logger);
    return 0;
}