#include <utils/hello.h>
#include "cliente.h"

int main(int argc, char* argv[]) {
    saludar("io");

    if (argc < 3) {
        printf("Uso: ./bin/io [Archivo Config] [Tipo]\n");
        return EXIT_FAILURE;
    }

    char* archivo_config = argv[1];
    char* io_tipo = argv[2];

    t_log* logger = log_create("io.log", "IO", true, LOG_LEVEL_INFO);
    
    log_info(logger, "Archivo de configuracion: %s", archivo_config);
    log_info(logger, "Tipo de IO: %s", io_tipo);

    t_config_io st_config = leer_configuracion(logger, archivo_config);

    log_info(logger, "IP Kernel: %s", st_config.ip_kernel);
    log_info(logger, "Puerto Kernel: %s", st_config.puerto_kernel);

    int conexion_kernel = init_cliente(logger, st_config.ip_kernel, st_config.puerto_kernel);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el kernel");
    }

    tipo_io tipo = obtener_tipo_io(io_tipo, logger);
    enviar_identificacion_modulo(conexion_kernel, MODULO_IO);
    send(conexion_kernel, &tipo, sizeof(int), 0);

    atender_io(conexion_kernel, logger, tipo);

    return 0;
}