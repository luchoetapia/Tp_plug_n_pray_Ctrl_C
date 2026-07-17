#include "hilo_ker_mem.h"

void* lanzar_dessuspension(void* arg) {
    (void) arg;
    intentar_dessuspension();
    return NULL;
}

void* hilo_ker_mem(void* arg) {
    int socket_ker_mem = *(int*) arg;
    free(arg);

    logear_info("Hilo de kernel memory iniciado");

    while (1) {
        int codigo_operacion = recibir_operacion(socket_ker_mem);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del kernel memory");
            break;
        }

        switch (codigo_operacion) {
            case OP_MEM_RESPUESTA : {
                int respuesta = recibir_respuesta_memoria(socket_ker_mem);
                        
                int* p_respuesta = malloc(sizeof(int));
                *p_respuesta = respuesta;

                logear_info("Respuesta: %d", *p_respuesta);
                        
                guardar_respuesta_creacion(p_respuesta);
                break;
            }

            case OP_MEM_DISPONIBLE: {
                recibir_buffer_dummy(socket_ker_mem);

                pthread_t hilo_new, hilo_dessusp;
                pthread_create(&hilo_new, NULL, memoria_disponible, NULL);
                pthread_detach(hilo_new);
                pthread_create(&hilo_dessusp, NULL, lanzar_dessuspension, NULL);
                pthread_detach(hilo_dessusp);
                break;
            }

            case OP_DESSUSPENDER_PROCESO: {
                int entro = recibir_respuesta_memoria(socket_ker_mem);
                guardar_respuesta_dessuspension(entro == 1);
                pthread_t pthread;
                pthread_create(&pthread, NULL, memoria_disponible, NULL);
                pthread_detach(pthread);

                break;
            }

            case OP_MEM_CORRUPTA: {
                recibir_buffer_dummy(socket_ker_mem);
                bsod(); // no retorna
                break;
            }

            case OP_IO_STDOUT: {
                char* msg = recibir_string(socket_ker_mem);
                recibir_msg_a_imprimir(msg);
                break;
            }

            case OP_MEM_ALLOC: {
                int exito = recibir_respuesta_memoria(socket_ker_mem);
                respuesta_mem_alloc(exito == 1);
                break;
            }

            case OP_MEM_FREE: {
                recibir_buffer_dummy(socket_ker_mem);
                respuesta_mem_free();
                break;
            }

            case OP_IO_STDIN: {
                recibir_buffer_dummy(socket_ker_mem);
                respuesta_io_stdin();
                break;
            }

            case OP_INIT_COMPACT: {
                recibir_buffer_dummy(socket_ker_mem);
                logear_info("## Inicio de compactación");
                manejo_compactacion_cpu();
                manejo_compactacion_planificador();
                
                pthread_mutex_lock(&mutex_envio_ker_mem);
                enviar_ok(socket_ker_mem);
                pthread_mutex_unlock(&mutex_envio_ker_mem);
                break;
            }

            case OP_END_COMPACT: {
                recibir_buffer_dummy(socket_ker_mem);
                pthread_t pthread;
                pthread_create(&pthread, NULL, manejo_fin_compactacion, NULL);
                pthread_detach(pthread);
                break;
            }
            default: {
                logear_error("Operacion desconocida recibida del kernel memory %d", codigo_operacion);
                break;
            }
        }
    }

    return NULL;
}

void* manejo_fin_compactacion(void* arg) {
    fin_compactacion_planificador();
    logear_info("## Fin de compactación");
    int cant_cpus = cant_cpus_disponibles();

    for (int i = 0; i < cant_cpus; i++) {
        ready_a_exec();
    }

    return NULL;
}

void* memoria_disponible(void* arg) {
    new_a_ready();
    reintentar_mem_alloc_pendientes();
    return NULL;
}
