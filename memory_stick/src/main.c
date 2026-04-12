#include <utils/hello.h>
#include "server.h"


int main(int argc, char* argv[]) {
    saludar("memory_stick");
    t_log* logger = log_create("stickLog.log", "STICK", true, LOG_LEVEL_INFO);
    struct_config st_config = leer_configuracion(logger);
    log_info(logger, "Puerto: %s", st_config.stick_port);
    return 0;
}


