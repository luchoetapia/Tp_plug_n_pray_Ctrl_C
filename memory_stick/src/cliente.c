#include "cliente.h"

extern void write_fisico(uint32_t offset, void* datos, uint32_t tamanio);
extern void* read_fisico(uint32_t offset, uint32_t tamanio);

int init_cliente(t_log* logger, char* ip, char* puerto) {
    
    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        log_error(logger, "Fallo al conectar con el kernel");
        return -1;
    }

    log_info(logger, "## Conectado a Kernel Memory");

    return conexion;
}

t_config_io leer_configuracion_cliente(t_log* logger, char* archivo_config) {

    t_config_io config_io;
    t_config* config = config_create(archivo_config);

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    
    char* dirIp= config_get_string_value(config, "IP_KERNELMEMORY");

    config_io.ip_kernelMemory= malloc(17);
    memccpy(config_io.ip_kernelMemory, dirIp, 0, 16);
    config_io.ip_kernelMemory[16] = '\0';

    char* direcPort= config_get_string_value(config, "PUERTO_KERNELMEMORY");

    config_io.puerto_kernelMemory= malloc(5);
    memccpy(config_io.puerto_kernelMemory, direcPort, 0, 4);
    config_io.puerto_kernelMemory[4] = '\0';

    config_destroy(config);
    return config_io;
}
void hilo_kernel_memory(void* arg) {
    int socket_kernel = (int)(intptr_t)arg;
    bool mantener_conexion = true;

    while (mantener_conexion) {
        int cod_op = recibir_operacion(socket_kernel);

        switch (cod_op) {
            case OP_MEM_WRITE: {
                uint32_t offset = 0, tamanio = 0;
                void* datos = NULL;
                // Faltaba deserializar: sin esto no se consumia el payload del
                // socket (desincronizaba el stream) ni se respondia el OK que
                // Kernel Memory espera en recibir_ok().
                recibir_write_memory_stick(socket_kernel, &offset, &tamanio, &datos);
                log_info(logger, "recibo pdidio de escritura");

                if (datos != NULL) {
                    write_fisico(offset, datos, tamanio); // Llamada generalizada
                    enviar_ok(socket_kernel);
                    free(datos);
                }
                break;
            }
            case OP_MEM_READ: {
                uint32_t offset = 0, tamanio = 0;
                recibir_read_memory_stick(socket_kernel, &offset, &tamanio); 
                log_info(logger, "recibo pdidio de lectura");


                void* datos_leidos = read_fisico(offset, tamanio); // Llamada generalizada
                if (datos_leidos != NULL) {
                    enviar_respuesta_read_memory_stick(socket_kernel, datos_leidos, tamanio); 
                    free(datos_leidos);
                }
                break;
            }
            case -1:
            default:
                log_warning(logger, "Se interrumpió el canal con Kernel Memory.");
                close(socket_kernel);
                mantener_conexion = false;
                break;
        }
    }
}