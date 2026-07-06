#include "conexiones.h"

#include <unistd.h>

// Serializa TODO envio al socket de Kernel Memory. Los hilos gestionar_kernel_memory
// (fetch/instruccion) y gestionar_kernel_scheduler (interrupcion, respuesta de
// syscall) escriben al mismo socket; sin esto los frames se intercalan, KM lee
// basura y devuelve un contexto/instruccion corrupto -> la MMU falla la traduccion.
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
    enviar_identificacion_modulo(socket, MODULO_CPU);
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
    while (1) {
        pedido_segment_max_size(conexion_kernel_memory);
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
                // Solo se ejecuta si la instruccion corresponde al proceso Y al PC que
                // la CPU espera. Un fetch viejo (proceso ya desalojado/finalizado, o un
                // PC anterior por doble fetch) se descarta: ejecutarlo avanzaria el PC
                // del proceso equivocado y lo correria fuera de rango (-> "FIN").
                bool debe_ejecutar = proceso_en_ejecucion
                                  && inst_pid == pid
                                  && inst_pc == (int) registros_cpu.PC;
                int quantum_actual = quantum;
                uint32_t pid_actual = pid;
                pthread_mutex_unlock(&mutex_ejecucion);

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

                if (quantum_actual == -1){
                    contexto_actual->registros = registros_cpu;
                    km_pedido_instruccion(conexion_kernel_memory, pid_actual, registros_cpu.PC);
                }
                else if (quantum_actual >= 1) {
                    pthread_mutex_lock(&mutex_ejecucion);
                    quantum--;
                    if (quantum == 0) {
                        // Desalojo por fin de quantum: NO se pide la proxima instruccion
                        // (un fetch-ahead quedaria pendiente y se ejecutaria en el proximo
                        // proceso). Se guarda el contexto y se avisa al scheduler.
                        contexto_actual->registros = registros_cpu;
                        km_enviar_contexto(conexion_kernel_memory, contexto_actual);
                        proceso_en_ejecucion = false;
                        pthread_mutex_unlock(&mutex_ejecucion);
                        enviar_proceso_fin_quantum(conexion_kernel_scheduler, pid, quantum);
                    } else {
                        km_pedido_instruccion(conexion_kernel_memory, pid_actual, registros_cpu.PC);
                        pthread_mutex_unlock(&mutex_ejecucion);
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
        int cod_op = recibir_operacion(conexion_kernel_scheduler);
        log_info(logger_k_s, "DEBUG: CPU recibió operacion: %d", cod_op);

        switch (cod_op) {
            case OP_ENVIAR_PID: {
                printf("envi de piid");
                proceso *proceso_recibido = recibir_proceso(conexion_kernel_scheduler);

                while (1) {
                    pthread_mutex_lock(&mutex_ejecucion);
                    bool tam_inicializado = tam_max_segmento > 0;
                    pthread_mutex_unlock(&mutex_ejecucion);
                    if (tam_inicializado) break;

                    log_warning(logger_k_s, "Aún no se inicializó tam_max_segmento. Esperando antes de despachar PID %u", proceso_recibido->pid);
                    usleep(10 * 1000);
                }

                pthread_mutex_lock(&mutex_ejecucion);
                pid = proceso_recibido->pid;
                quantum = proceso_recibido->quantum;
                proceso_en_ejecucion = true;
                uint32_t pid_copy = pid;
                pthread_mutex_unlock(&mutex_ejecucion);
                log_info(logger_k_s, "Recibido PID %u para ejecutar", pid_copy);
                km_pedido_contexto(conexion_kernel_memory, pid_copy);
                free(proceso_recibido);
                break;
            }
            case OP_INTERRUPCION: {
                // Consumir el [size][stream] del paquete (aunque sea vacio); si no,
                // esos bytes quedan en el socket y el proximo recibir_operacion los
                // lee como "opcode 0" (Operación desconocida del Scheduler: 0).
                recibir_buffer_dummy(conexion_kernel_scheduler);
                log_info(logger_k_s, "## Interrupción recibida");
                log_info(logger_k_s, "Interrupción confirmada para el PID actual (%u). Deteniendo ejecución.", pid);
                pthread_mutex_lock(&mutex_ejecucion);
                km_enviar_contexto(conexion_kernel_memory, contexto_actual);
                pthread_mutex_unlock(&mutex_ejecucion);
                proceso_en_ejecucion = false;
                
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