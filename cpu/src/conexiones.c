#include "conexiones.h"

static void liberar_contexto_local(t_contexto_ejecucion* contexto)
{
    if (contexto == NULL) {
        return;
    }

    if (contexto->tabla_segmentos != NULL) {
        void destruir_segmento(void* elem)
        {
            free(elem);
        }

        list_destroy_and_destroy_elements(contexto->tabla_segmentos, destruir_segmento);
    }

    free(contexto);
}

void identificarse_con_servidor(int socket, t_log* logger) {
    enviar_identificacion_modulo(socket, MODULO_CPU);
    log_info(logger, "Enviada la identificacion al socket %d", socket);
}

// Devuelve true si la CPU debe seguir pidiendo instrucciones del mismo proceso,
// false si el proceso devolvio el control al kernel (syscall bloqueante / EXIT).
bool parsear_y_ejecutar(char* instruccion_completa) {
    if (instruccion_completa == NULL) {
        return true;
    }
    char** partes = string_split(instruccion_completa, " ");
    char* nombre = partes[0];
    char** parametros = partes + 1;
    bool sigue_en_cpu = ejecutar_instruccion(nombre, parametros);
    string_array_destroy(partes);
    return sigue_en_cpu;
}

void* gestionar_kernel_memory(void* args) {
    t_log* logger_k_m = (t_log*)args;
    log_info(logger_k_m, "Hilo de Kernel Memory Iniciado %d", conexion_kernel_memory);
    pedido_segment_max_size(conexion_kernel_memory);
    if(recibir_operacion(conexion_kernel_memory)!=OP_SEG_MAX_SIZE) 
        log_info(logger_k_m,"no se  esta enviando el tamaño maximo de segmento");
    tam_max_segmento = recibir_segment_max_size(conexion_kernel_memory);
    log_info(logger_k_m, "Tamaño máximo de segmento recibido: %u bytes", tam_max_segmento);

    while (1) {
        int cod_op = recibir_operacion(conexion_kernel_memory);
        switch (cod_op) {
            case OP_NUEVO_MEMORY_STICK: {
                char *ip_stick, *puerto_stick = NULL;
                uint32_t tamanio;
                recibir_info_memory_stick(conexion_kernel_memory, &ip_stick, &puerto_stick, &tamanio);
                int socket_nuevo_stick = crear_conexion(ip_stick, puerto_stick);
                if (socket_nuevo_stick == -1) {
                    log_error(logger_k_m, "No se pudo conectar al Memory Stick %s:%s", ip_stick, puerto_stick);
                    free(ip_stick);
                    free(puerto_stick);
                    break;
                }

                t_memory_stick_conexion* args_memory_stick = malloc(sizeof(t_memory_stick_conexion));
                args_memory_stick->socket = socket_nuevo_stick;
                args_memory_stick->ip = strdup(ip_stick);
                args_memory_stick->puerto = strdup(puerto_stick);
                args_memory_stick->tamanio = tamanio;
                args_memory_stick->logger = logger_k_m;
                pthread_mutex_lock(&mutex_memory_sticks);
                list_add(memory_sticks, args_memory_stick);
                pthread_mutex_unlock(&mutex_memory_sticks);
                log_info(logger_k_m, "Conexión exitosa a Memory Stick: %s:%s", ip_stick, puerto_stick);
                enviar_identificacion_cpu(socket_nuevo_stick, id_cpu);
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
                pthread_mutex_lock(&mutex_ejecucion);
                liberar_contexto_local(contexto_actual);
                contexto_actual = contexto;
                actualizar_regitros(&(contexto->registros));
                registros_cpu.PC += 1;
                uint32_t pc_actual = registros_cpu.PC;
                uint32_t pid_actual = pid;
                pthread_mutex_unlock(&mutex_ejecucion);
                // Log obligatorio de FETCH.
                log_info(logger_k_m, "## PID: %u - FETCH - Program Counter: %u", pid_actual, pc_actual);
                enviar_pedido_instruccion(conexion_kernel_memory, pid_actual, pc_actual);
                break;
            }
            case OP_INSTRUCCION: {
                char* instruccion = recibir_instruccion(conexion_kernel_memory);
                pthread_mutex_lock(&mutex_ejecucion);
                bool debe_ejecutar = proceso_en_ejecucion;
                int quantum_actual = quantum;
                uint32_t pid_actual = pid;
                pthread_mutex_unlock(&mutex_ejecucion);
                
                if (debe_ejecutar) {
                    bool sigue_en_cpu = parsear_y_ejecutar(instruccion);

                    // Syscall que devuelve el control al kernel (EXIT/SLEEP/STDIN/STDOUT):
                    // el proceso sale de EXEC. La CPU deja de pedir instrucciones y espera
                    // a que el scheduler despache el proximo proceso (OP_ENVIAR_PID).
                    if (!sigue_en_cpu) {
                        pthread_mutex_lock(&mutex_ejecucion);
                        proceso_en_ejecucion = false;
                        pthread_mutex_unlock(&mutex_ejecucion);
                        break;
                    }

                    if (quantum_actual == -1){
                        enviar_pedido_instruccion(conexion_kernel_memory, pid_actual, registros_cpu.PC);
                    }
                    else if (quantum_actual >= 1) {
                        pthread_mutex_lock(&mutex_ejecucion);
                        enviar_pedido_instruccion(conexion_kernel_memory, pid_actual, registros_cpu.PC);
                        quantum--;
                        if (quantum == 0) {
                            printf("LLego a terminn quaantum");
                            proceso_en_ejecucion = false;

                            pthread_mutex_unlock(&mutex_ejecucion);
                            enviar_proceso_fin_quantum(conexion_kernel_scheduler, pid, quantum);
                        } else {
                            pthread_mutex_unlock(&mutex_ejecucion);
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
                pthread_mutex_lock(&mutex_ejecucion);
                pid = proceso_recibido->pid;
                quantum = proceso_recibido->quantum;
                proceso_en_ejecucion = true;
                uint32_t pid_copy = pid;
                pthread_mutex_unlock(&mutex_ejecucion);
                log_info(logger_k_s, "Recibido PID %u para ejecutar", pid_copy);
                enviar_pedido_contexto(conexion_kernel_memory, pid_copy);
                free(proceso_recibido);
                break;
            }
            case OP_INTERRUPCION: {
                proceso *proceso_a_interrumpir = recibir_proceso(conexion_kernel_scheduler);
                uint32_t pid_interrupcion = proceso_a_interrumpir->pid;
                log_info(logger_k_s, "## Interrupción recibida");
                log_info(logger_k_s, "Recibida señal de interrupción para el PID: %u", pid_interrupcion);
                pthread_mutex_lock(&mutex_ejecucion);
                if (pid_interrupcion == pid) {
                    log_info(logger_k_s, "Interrupción confirmada para el PID actual (%u). Deteniendo ejecución.", pid);
                    proceso_en_ejecucion = false;
                }
                pthread_mutex_unlock(&mutex_ejecucion);
                free(proceso_a_interrumpir);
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