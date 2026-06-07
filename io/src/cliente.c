#include "cliente.h"

int init_cliente(t_log* logger, char* ip, char* puerto) {

    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        log_error(logger, "Fallo al conectar con el kernel");
        return -1;
    }

    log_info(logger, "Conexion establecida con el kernel scheduler");

    

    return conexion;
}

 t_config_io leer_configuracion(t_log* logger, char* path_config) {
    t_config_io config_io;
    t_config* config = config_create(path_config);

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    
    char* dirIp= config_get_string_value(config, "IP_KERNELSCH");

    config_io.ip_kernel= malloc(17);
    memccpy(config_io.ip_kernel, dirIp, 0, 16);
    config_io.ip_kernel[16] = '\0';

    char* direcPort= config_get_string_value(config, "PUERTO_KERNELSCH");

    config_io.puerto_kernel= malloc(5);
    memccpy(config_io.puerto_kernel, direcPort, 0, 4);
    config_io.puerto_kernel[4] = '\0';

    config_destroy(config);
    return config_io;
}
tipo_io obtener_tipo_io(char* tipo_io, t_log* logger) {
    if (strcmp(tipo_io, "STDIN") == 0) {
        log_info(logger, "IO tipo STDIN");
        return IO_STDIN;
    }
    else if (strcmp(tipo_io, "STDOUT") == 0) {
        log_info(logger, "IO tipo STDOUT");
        return IO_STDOUT;
    }
    else if (strcmp(tipo_io, "SLEEP") == 0) {
        log_info(logger, "IO tipo SLEEP");
        return IO_SLEEP;
    }
    else {
        log_error(logger, "Tipo de IO desconocido");
        exit(EXIT_FAILURE);
    }
}
void atender_io(int conexion_kernel, t_log* logger, tipo_io tipo) {
    while (1) {
        log_info(logger, "Esperando peticiones del Kernel...");
        int cod_op = recibir_operacion(conexion_kernel);
        log_info(logger, "cod_op recibido: %d", cod_op);

        switch (cod_op) {
            case OP_IO:
                log_info(logger, "Recibi una solicitud de IO");

                ejecutar_io(conexion_kernel, logger, tipo);

                break;

            case -1:
                log_error(logger, "Se desconecto el Kernel");
                return;

            default:
                log_warning(logger, "Operacion desconocida recibida del Kernel: %d", cod_op);
                break;
        }
    }
}
void ejecutar_io(int conexion_kernel, t_log* logger, tipo_io tipo) {
    switch (tipo) {
        case IO_STDIN:
            ejecutar_stdin(conexion_kernel, logger);
            break;

        case IO_STDOUT:
            ejecutar_stdout(conexion_kernel, logger);
            break;

        case IO_SLEEP:
            ejecutar_sleep(conexion_kernel, logger);
            break;

        default:
            log_error(logger, "Tipo de IO invalido");
            break;
    }
}
void ejecutar_stdin(int conexion_kernel, t_log* logger) {
    int size = 0;
    void* buffer_recibido = recibir_buffer(&size, conexion_kernel);

    if (buffer_recibido == NULL) {
        log_error(logger, "STDIN - Error recibiendo buffer");
        return;
    }

    int tamanio_dato;
    int cantidad_bytes;

    memcpy(&tamanio_dato, buffer_recibido, sizeof(int));
    memcpy(&cantidad_bytes, buffer_recibido + sizeof(int), sizeof(int));

    free(buffer_recibido);

    log_info(logger, "STDIN - Cantidad de bytes solicitada: %d", cantidad_bytes);

    char* input = malloc(256);
    char* resultado = malloc(cantidad_bytes);

    printf("Ingrese texto: ");
    fgets(input, 256, stdin);

    input[strcspn(input, "\n")] = '\0';

    memset(resultado, '\0', cantidad_bytes);
    strncpy(resultado, input, cantidad_bytes);

    log_info(logger, "STDIN - Texto ingresado: %s", resultado);

    t_paquete* paquete = crear_paquete(OP_IO_FIN);
    agregar_a_paquete(paquete, resultado, cantidad_bytes);
    enviar_paquete(paquete, conexion_kernel);
    eliminar_paquete(paquete);

    free(input);
    free(resultado);
}
void ejecutar_stdout(int conexion_kernel, t_log* logger) {
    char* mensaje = recibir_string(conexion_kernel);

    if (mensaje == NULL) {
        log_error(logger, "STDOUT - Error recibiendo mensaje");
        return;
    }

    printf("%s\n", mensaje);
    log_info(logger, "STDOUT - Mensaje recibido: %s", mensaje);

    free(mensaje);

    t_paquete* paquete = crear_paquete(OP_IO_FIN);
    enviar_paquete(paquete, conexion_kernel);
    eliminar_paquete(paquete);
}
void ejecutar_sleep(int conexion_kernel, t_log* logger) {
    int size = 0;
    void* buffer = recibir_buffer(&size, conexion_kernel);

    if (buffer == NULL) {
        log_error(logger, "SLEEP - Error recibiendo buffer");
        return;
    }

    int tamanio_dato;
    int tiempo_ms;

    memcpy(&tamanio_dato, buffer, sizeof(int));
    memcpy(&tiempo_ms, buffer + sizeof(int), sizeof(int));

    free(buffer);

    log_info(logger, "SLEEP - tiempo_ms recibido: %d", tiempo_ms);

    usleep(tiempo_ms * 1000);

    log_info(logger, "SLEEP - Finalizado");

    t_paquete* paquete = crear_paquete(OP_IO_FIN);
    enviar_paquete(paquete, conexion_kernel);
    eliminar_paquete(paquete);
}
void enviar_tipo_io(int conexion_kernel, tipo_io tipo){
    t_paquete* paquete = crear_paquete(OP_TIPO_IO);

    agregar_a_paquete(paquete, &tipo, sizeof(tipo_io));

    enviar_paquete(paquete, conexion_kernel);
    eliminar_paquete(paquete);
}
