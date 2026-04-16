#include <utils.h>

void logear_info(char* msg) {
    t_log* logger = log_create(
        "kernel_scheduler.log",
        "logs_kernel_scheduler",
        true,
        LOG_LEVEL_INFO
    );
    printf("%s\n", msg);
    log_info(logger, msg);
    log_destroy(logger);
}

void logear_error(char* msg) {
    t_log* logger = log_create(
        "kernel_scheduler.log",
        "logs_kernel_scheduler",
        true,
        LOG_LEVEL_ERROR
    );

    log_error(logger, msg);
    log_destroy(logger);
}