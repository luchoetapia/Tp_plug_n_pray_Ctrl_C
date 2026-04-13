#include <utils/hello.h>
#include "server.h"

int main(int argc, char* argv[]){
    saludar("memory_stick");
    logger = log_create("stickLog.log", "STICK", true, LOG_LEVEL_INFO);
    struct_config st_config = leer_configuracion(logger);
    log_info(logger, "Puerto: %s", st_config.stick_port);

    int serverMS = init_server(logger, st_config.stick_port);
    
    if(serverMS == -1){
        log_error(logger, "Fallo en el servidor del memory stick");
    }

    return 0;
}


