#include <utils/hello.h>
#include "cliente.h"

int main(int argc, char* argv[]) {
    saludar("io");
    t_log* logger = log_create("io.log", "IO", true, LOG_LEVEL_INFO);

    t_config_io st_config = leer_configuracion(logger);

    log_info(logger, "IP Kernel: %s", st_config.ip_kernel);
    log_info(logger, "Puerto Kernel: %s", st_config.puerto_kernel);

    int conexion_kernel = init_cliente(logger, st_config.ip_kernel, st_config.puerto_kernel);

    if (conexion_kernel == -1) {
        log_error(logger, "Fallo en la conexion con el kernel");
    }

    return 0;
}
