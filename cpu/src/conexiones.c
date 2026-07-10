#include "conexiones.h"

#include <unistd.h>


static pthread_mutex_t mutex_envio_kmemory = PTHREAD_MUTEX_INITIALIZER;

static void km_pedido_instruccion(int socket, uint32_t pid, uint32_t pc) {
    pthread_mutex_lock(&mutex_envio_kmemory);
    enviar_pedido_instruccion(socket, pid, pc);
    pthread_mutex_unlock(&mutex_envio_kmemory);
}
static void km_enviar_contexto(int socket, t_contexto_ejecucion* ctx) {
    pthread_mutex_lock(&mutex_envio_kmemory);
    enviar_contexto(socket, ctx);
    pthread_mutex_unlock(&mutex_envio_kmemory);
}
static void km_pedido_contexto(int socket, uint32_t pid) {
    pthread_mutex_lock(&mutex_envio_kmemory);
    enviar_pedido_contexto(socket, pid);
    pthread_mutex_unlock(&mutex_envio_kmemory);
}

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
    enviar_identificacion_cpu(socket, id_cpu);
    log_info(logger, "Enviada la identificacion al socket %d", socket);
}

static void procesar_nuevo_memory_stick(t_log* logger_k_m)
{
    char *ip_stick, *puerto_stick = NULL;
    uint32_t tamanio;
    recibir_info_memory_stick(conexion_kernel_memory, &ip_stick, &puerto_stick, &tamanio);
    int socket_nuevo_stick = crear_conexion(ip_stick, puerto_stick);
    if (socket_nuevo_stick == -1) {
        log_error(logger_k_m, "No se pudo conectar al Memory Stick %s:%s", ip_stick, puerto_stick);
        free(ip_stick);
        free(puerto_stick);
        return;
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
}

static bool inicializar_tam_max_segmento(t_log* logger_k_m)
{
    pedido_segment_max_size(conexion_kernel_memory);

    while (1) {
        int cod_op = recibir_operacion(conexion_kernel_memory);

        if (cod_op == -1) {
            log_error(logger_k_m, "Desconexión de Kernel Memory al pedir tamaño máximo de segmento");
            return false;
        }

        switch (cod_op) {
            case OP_SEG_MAX_SIZE: {
                uint32_t recibido = recibir_segment_max_size(conexion_kernel_memory);
                if (recibido == 0) {
                    log_warning(logger_k_m, "Kernel Memory devolvió tam_max_segmento=0. Reintentando pedido.");
                    pedido_segment_max_size(conexion_kernel_memory);
                    continue;
                }

                pthread_mutex_lock(&mutex_ejecucion);
                tam_max_segmento = recibido;
                pthread_mutex_unlock(&mutex_ejecucion);
                log_info(logger_k_m, "Tamaño máximo de segmento recibido: %u bytes", recibido);
                return true;
            }
            case OP_NUEVO_MEMORY_STICK:
                procesar_nuevo_memory_stick(logger_k_m);
                break;
            default:
                // Mantiene sincronizado el stream ante mensajes inesperados.
                log_warning(logger_k_m, "Operación inesperada %d durante init de tam_max_segmento. Se descarta payload.", cod_op);
                recibir_buffer_dummy(conexion_kernel_memory);
                break;
        }
    }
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
    if (!inicializar_tam_max_segmento(logger_k_m)) {
        return NULL;
    }

    while (1) {
        int cod_op = recibir_operacion(conexion_kernel_memory);
        switch (cod_op) {
            case OP_NUEVO_MEMORY_STICK: {
                procesar_nuevo_memory_stick(logger_k_m);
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
                uint32_t pc_actual = registros_cpu.PC;
                uint32_t pid_actual = pid;
                pthread_mutex_unlock(&mutex_ejecucion);

                // Log obligatorio de FETCH.
                log_info(logger_k_m, "## PID: %u - FETCH - Program Counter: %u", pid_actual, pc_actual);
                km_pedido_instruccion(conexion_kernel_memory, pid_actual, pc_actual);
                
                break;
            }
            case OP_INSTRUCCION: {
                uint32_t inst_pid = 0;
                int inst_pc = -1;
                char* instruccion = recibir_instruccion(conexion_kernel_memory, &inst_pid, &inst_pc);

                pthread_mutex_lock(&mutex_ejecucion);
                // Desalojo por interrupcion del scheduler (fin de quantum / prioridad):
                // se descarta la instruccion y se devuelve el control con fin_quantum.
                bool interrumpido = hay_interrupcion && proceso_en_ejecucion;
                if (interrumpido) {
                    hay_interrupcion = false;
                    proceso_en_ejecucion = false;
                    contexto_actual->registros = registros_cpu;
                }
                // Solo se ejecuta si la instruccion corresponde al proceso Y al PC que
                // la CPU espera. Un fetch viejo (proceso ya desalojado/finalizado, o un
                // PC anterior por doble fetch) se descarta: ejecutarlo avanzaria el PC
                // del proceso equivocado y lo correria fuera de rango (-> "FIN").
                bool debe_ejecutar = !interrumpido
                                  && proceso_en_ejecucion
                                  && inst_pid == pid
                                  && inst_pc == (int) registros_cpu.PC;
                uint32_t pid_actual = pid;
                pthread_mutex_unlock(&mutex_ejecucion);

                if (interrumpido) {
                    free(instruccion);
                    km_enviar_contexto(conexion_kernel_memory, contexto_actual);
                    enviar_proceso_fin_quantum(conexion_kernel_scheduler, pid_actual);
                    break;
                }

                if (!debe_ejecutar) {
                    free(instruccion);
                    break;
                }

                bool sigue_en_cpu = parsear_y_ejecutar(instruccion);
                free(instruccion);

                if (!sigue_en_cpu) {
                    pthread_mutex_lock(&mutex_ejecucion);
                    contexto_actual->registros = registros_cpu;
                    km_enviar_contexto(conexion_kernel_memory, contexto_actual);
                    proceso_en_ejecucion = false;
                    pthread_mutex_unlock(&mutex_ejecucion);
                    break;
                }

                // El quantum lo maneja el Kernel Scheduler (OP_INTERRUPCION); la CPU
                // solo sigue pidiendo instrucciones.
                pthread_mutex_lock(&mutex_ejecucion);
                contexto_actual->registros = registros_cpu;
                uint32_t pc_siguiente = registros_cpu.PC;
                pthread_mutex_unlock(&mutex_ejecucion);
                km_pedido_instruccion(conexion_kernel_memory, pid_actual, pc_siguiente);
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
        int cod_op = recibir_operacion(conexion_kernel_scheduler);
        log_info(logger_k_s, "DEBUG: CPU recibió operacion: %d", cod_op);

        switch (cod_op) {
            case OP_ENVIAR_PID: {
                uint32_t pid_recibido = recibir_pid(conexion_kernel_scheduler);

                while (1) {
                    pthread_mutex_lock(&mutex_ejecucion);
                    bool tam_inicializado = tam_max_segmento > 0;
                    pthread_mutex_unlock(&mutex_ejecucion);
                    if (tam_inicializado) break;

                    log_warning(logger_k_s, "Aún no se inicializó tam_max_segmento. Esperando antes de despachar PID %u", pid_recibido);
                    usleep(10 * 1000);
                }

                pthread_mutex_lock(&mutex_ejecucion);
                pid = pid_recibido;
                proceso_en_ejecucion = true;
                hay_interrupcion = false;
                uint32_t pid_copy = pid;
                pthread_mutex_unlock(&mutex_ejecucion);
                log_info(logger_k_s, "Recibido PID %u para ejecutar", pid_copy);
                km_pedido_contexto(conexion_kernel_memory, pid_copy);
                break;
            }
            case OP_INTERRUPCION: {
                // Consumir el [size][stream] del paquete (aunque sea vacio); si no,
                // esos bytes quedan en el socket y el proximo recibir_operacion los
                // lee como "opcode 0" (Operación desconocida del Scheduler: 0).
                recibir_buffer_dummy(conexion_kernel_scheduler);

                // Solo se marca el flag: el desalojo (guardar contexto + fin_quantum)
                // lo hace el hilo de ejecucion, para no escribir el socket del
                // scheduler en paralelo con las syscalls.
                pthread_mutex_lock(&mutex_ejecucion);
                uint32_t pid_int = pid;
                if (proceso_en_ejecucion)
                    hay_interrupcion = true;
                pthread_mutex_unlock(&mutex_ejecucion);

                log_info(logger_k_s, "## Interrupción recibida para el PID %u", pid_int);
                break;
            }
            case OP_MEM_ALLOC:
            case OP_MEM_FREE: {
                // Consumir el [size][stream] del paquete para no desincronizar el
                // stream (ver comentario en OP_INTERRUPCION).
                recibir_buffer_dummy(conexion_kernel_scheduler);
                pthread_mutex_lock(&mutex_ejecucion);
                uint32_t pid_actual = pid;
                proceso_en_ejecucion = true;
                pthread_mutex_unlock(&mutex_ejecucion);

                log_info(logger_k_s, "Respuesta de memoria recibida (%s) para PID %u. Refrescando contexto.",
                        cod_op == OP_MEM_ALLOC ? "MEM_ALLOC" : "MEM_FREE", pid_actual);
                km_pedido_contexto(conexion_kernel_memory, pid_actual);
                break;
            }
            case OP_PASO_MUTEX: {
                // El proceso tomo el mutex (estaba libre): reanuda la ejecucion.
                recibir_buffer_dummy(conexion_kernel_scheduler);
                pthread_mutex_lock(&mutex_ejecucion);
                uint32_t pid_actual = pid;
                proceso_en_ejecucion = true;
                pthread_mutex_unlock(&mutex_ejecucion);

                log_info(logger_k_s, "Mutex tomado para PID %u. Continuando ejecución.", pid_actual);
                km_pedido_contexto(conexion_kernel_memory, pid_actual);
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