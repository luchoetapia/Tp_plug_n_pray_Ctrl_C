#include "conexiones.h"

void identificarse_con_servidor(int socket, t_log* logger) {
    enviar_identificacion_modulo(socket, MODULO_CPU);
    log_info(logger, "Enviada la identificacion al socket %d", socket);
}

void parsear_y_ejecutar(char* instruccion_completa) {
    if (instruccion_completa == NULL) {
        return;
    }
    char** partes = string_split(instruccion_completa, " ");
    char* nombre = partes[0];
    char** parametros = partes + 1;
    ejecutar_instruccion(nombre, parametros);
    string_array_destroy(partes);
}

void* gestionar_memory_stick(void* args) {
    t_memory_stick_conexion* args_stick = (t_memory_stick_conexion*)args;
    log_info(args_stick->logger, "Hilo de Memory Stick iniciado %d", args_stick->socket);
    free(args_stick);
    return NULL;
}

void* gestionar_kernel_memory(void* args) {
    t_log* logger_k_m = (t_log*)args;
    log_info(logger_k_m, "Hilo de Kernel Memory Iniciado %d", conexion_kernel_memory);

    while (1) {
        int cod_op = recibir_operacion(conexion_kernel_memory);
        switch (cod_op) {
            case OP_NUEVO_MEMORY_STICK: {
                char *ip_stick, *puerto_stick = NULL;
                recibir_info_memory_stick(conexion_kernel_memory, &ip_stick, &puerto_stick);
                int socket_nuevo_stick = crear_conexion(ip_stick, puerto_stick);
                pthread_t hilo_memory_stick;
                t_memory_stick_conexion* args_memory_stick = malloc(sizeof(t_memory_stick_conexion));
                args_memory_stick->socket = socket_nuevo_stick;
                args_memory_stick->ip = ip_stick;
                args_memory_stick->puerto = puerto_stick;
                args_memory_stick->logger = logger_k_m;
                list_add(memory_sticks, args_memory_stick);
                pthread_create(&hilo_memory_stick, NULL, gestionar_memory_stick, args_memory_stick);
                if (socket_nuevo_stick != -1) {
                    log_info(logger_k_m, "Conexión exitosa a Memory Stick: %s:%s", ip_stick, puerto_stick);
                    enviar_identificacion_modulo(socket_nuevo_stick, MODULO_CPU);
                }
                free(ip_stick);
                free(puerto_stick);
                break;
            }
            case -1:
                log_warning(logger_k_m, "Operación desconocida del Kernel Memory: %d", cod_op);
                log_error(logger_k_m, "Desconexión de Kernel Memory");
                return NULL;
            case OP_ACTUALIZAR_CONTEXTO: {
                t_contexto_ejecucion *contexto = recibir_contexto(conexion_kernel_memory);
                actualizar_regitros(&(contexto->registros));
                registros_cpu.PC += 1;
                printf("Valor del PC: %u\n", registros_cpu.PC);
                enviar_pedido_instruccion(conexion_kernel_memory, pid, registros_cpu.PC);
                break;
            }
            case OP_INSTRUCCION: {
                char* instruccion = recibir_instruccion(conexion_kernel_memory);
                if (proceso_en_ejecucion) {
                    if (quantum == -1) parsear_y_ejecutar(instruccion);
                    else if (quantum >= 1) {
                        parsear_y_ejecutar(instruccion);
                        quantum--;
                        if (quantum == 0) {
                            printf("LLego a terminn quaantum");
                            proceso_en_ejecucion = false;
                            enviar_proceso_fin_quantum(conexion_kernel_scheduler, pid, quantum);
                        }
                    }
                }
                break;
            }
        }
    }
    return NULL;
}

void* gestionar_kernel_scheduler(void* args) {
    t_log* logger_k_s = (t_log*)args;
    log_info(logger_k_s, "Hilo de Kernel Scheduler Iniciado %d", conexion_kernel_scheduler);

    while (1) {
        printf("ESt\n");
        int cod_op = recibir_operacion(conexion_kernel_scheduler);
        log_info(logger_k_s, "DEBUG: CPU recibió operacion: %d", cod_op);

        switch (cod_op) {
            case OP_ENVIAR_PID: {
                printf("envi de piid");
                proceso *proceso_recibido = recibir_proceso(conexion_kernel_scheduler);
                pid = proceso_recibido->pid;
                quantum = proceso_recibido->quantum;
                log_info(logger_k_s, "Recibido PID %u para ejecutar", pid);
                proceso_en_ejecucion = true;
                enviar_pedido_contexto(conexion_kernel_memory, pid);
                free(proceso_recibido);
                break;
            }
            case OP_INTERRUPCION: {
                proceso *proceso_a_interrumpir = recibir_proceso(conexion_kernel_scheduler);
                uint32_t pid_interrupcion = proceso_a_interrumpir->pid;
                log_info(logger_k_s, "Recibida señal de interrupción para el PID: %u", pid_interrupcion);
                if (pid_interrupcion == pid) {
                    log_info(logger_k_s, "Interrupción confirmada para el PID actual (%u). Deteniendo ejecución.", pid);
                    proceso_en_ejecucion = false;
                    t_contexto_ejecucion *contexto_proceso;
                    contexto_proceso->pid=pid;
                    contexto_proceso->registros=registros_cpu;
                    enviar_contexto(conexion_kernel_memory,contexto_proceso);
                    

                }
                break;
            }
            case -1:
                log_error(logger_k_s, "Desconexión de Kernel Memory");
                return NULL;
            default:
                log_warning(logger_k_s, "Operación desconocida del Scheduler: %d", cod_op);
                break;
        }
    }
    return NULL;
}