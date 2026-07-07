
#include "server.h"

struct_config leer_configuracion(t_log* logger, char* archivo_config) {
    struct_config st_config; 
    t_config* configuration = config_create(archivo_config);
    
    //LEE EL PUERTO INICIAL
    char* dirIp = config_get_string_value(configuration, "IP_STICK");
    char* dirPort = config_get_string_value(configuration, "STICK_PORT");
    
    st_config.stick_port = malloc(5);
    memccpy(st_config.stick_port, dirPort, 0, 4);
    st_config.stick_port[4] = '\0'; 
    
    st_config.ip_stick = malloc(17);
    memccpy(st_config.ip_stick, dirIp, 0, 16);
    st_config.ip_stick[16] = '\0';

    st_config.memory_delay = config_get_int_value(configuration, "MEMORY_DELAY");
    log_info(logger, "Delay de Memoria: %d ms", st_config.memory_delay);
    

    log_info(logger, "Puerto: %s", st_config.stick_port);
    config_destroy(configuration);

    return st_config;
}

int init_server(t_log* logger, char* stick_port){
    int servidor = iniciar_servidor(stick_port);

    if (servidor == -1) {
        return servidor;
    }

    log_info(logger, "El memory stick se levanto correctamente");
    return servidor;

}
int establecer_conexion(t_log* logger,int servidor){
   
    int socket_cliente = esperar_cliente(servidor);
    
    if (socket_cliente < 0) {
        return -1;
    }

    log_info(logger, "Se conecto un cliente");
    return socket_cliente;
}
void write_fisico(uint32_t offset, void* datos, uint32_t tamanio) {
    // Simular la latencia del hardware antes de tocar el malloc
    usleep(st_config.memory_delay * 1000);

    // No escribir fuera del espacio reservado (evita segfault ante offset invalido)
    if ((uint64_t) offset + tamanio > tamanio_memoria) {
        log_error(logger, "Escritura fuera de rango: offset %u + tamanio %u > %u", offset, tamanio, tamanio_memoria);
        return;
    }

    // Copiar los bytes en la posición exacta del almacenamiento
    pthread_mutex_lock(&mutex_espacio_memoria);
    memcpy(espacio_memoria_real + offset, datos, tamanio);
    pthread_mutex_unlock(&mutex_espacio_memoria);

    // Log mínimo y obligatorio de escritura [cite: 380, 526]
    log_info(logger, "## Escritura de %d bytes", tamanio);
}
void* read_fisico(uint32_t offset, uint32_t tamanio) {
    // Simular la latencia del hardware
    usleep(st_config.memory_delay * 1000);

    // No leer fuera del espacio reservado (evita segfault ante offset invalido)
    if ((uint64_t) offset + tamanio > tamanio_memoria) {
        log_error(logger, "Lectura fuera de rango: offset %u + tamanio %u > %u", offset, tamanio, tamanio_memoria);
        return NULL;
    }

    void* buffer = malloc(tamanio);
    if (buffer == NULL) return NULL;

    // Extraer los bytes solicitados
    pthread_mutex_lock(&mutex_espacio_memoria);
    memcpy(buffer, espacio_memoria_real + offset, tamanio);
    pthread_mutex_unlock(&mutex_espacio_memoria);

    // Log mínimo y obligatorio de lectura
    log_info(logger, "## Lectura de %d bytes", tamanio);

    return buffer;
}
void hilo_cliente_cpu(void* arg) {
    int socket_cpu = (int)(intptr_t)arg;
    bool mantener_conexion = true;

    while (mantener_conexion) {
        int cod_op = recibir_operacion(socket_cpu);

        switch (cod_op) {
            case OP_IDENTIFICACION_MODULO: {
                char* id_cpu = NULL;
                t_modulo modulo = recibir_identificacion_cpu(socket_cpu, &id_cpu);
                if (modulo == MODULO_CPU) {
                    log_info(logger, "## CPU %s Conectada", id_cpu != NULL ? id_cpu : "?"); // Log obligatorio
                }
                if (id_cpu != NULL) free(id_cpu);
                break;
            }
            case OP_MEM_WRITE: {
                uint32_t offset = 0, tamanio = 0;
                void* datos = NULL;
                recibir_write_memory_stick(socket_cpu, &offset, &tamanio, &datos);
                log_info(logger, "recibo pdidio de escritura");


                if (datos != NULL) {
                    write_fisico(offset, datos, tamanio); // Llamada generalizada
                    enviar_ok(socket_cpu);
                    free(datos);
                }
                break;
            }
            case OP_MEM_READ: {
                uint32_t offset = 0, tamanio = 0;
                recibir_read_memory_stick(socket_cpu, &offset, &tamanio);
                log_info(logger, "recibo pdidio de lectura");


                void* datos_leidos = read_fisico(offset, tamanio); // Llamada generalizada
                if (datos_leidos != NULL) {
                    enviar_respuesta_read_memory_stick(socket_cpu, datos_leidos, tamanio);
                    free(datos_leidos);
                }
                break;
            }
            case -1:
            default:
                log_warning(logger, "Una CPU se desconectó del Memory Stick.");
                close(socket_cpu);
                mantener_conexion = false;
                break;
        }
    }
}