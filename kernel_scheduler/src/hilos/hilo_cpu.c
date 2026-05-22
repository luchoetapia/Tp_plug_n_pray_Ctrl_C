#include <hilos/hilo_cpu.h>

void* hilo_cpu(void* arg) {
    int conexion_cpu = *(int*) arg;
    free(arg);

    logear_info("Entro al hilo de CPU");
    while (1) {
        int codigo_operacion = recibir_operacion(conexion_cpu);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del kernel memory");
            break;
        }

        switch (codigo_operacion) {
            case OP_CREAR_PROCESO: {
                char* path = recibir_string(conexion_cpu);
                logear_info("Recibido pedido para crear proceso: %s", path);

                if (path == NULL) {
                    logear_error("Error al recibir el path del proceso a crear");
                    break;
                }

                guardar_nuevo_en_new(path);
                free(path);

                break;
            }
            //manejo de syscall que manda cpu
            case OP_SYSCALL: {
                logear_info("SCHEDULER RECIBIO OP_SYSCALL\n");

                uint32_t pid;
                char* syscall_completa;

                recibir_syscall(conexion_cpu, &pid, &syscall_completa);


                if (syscall_completa == NULL) {
                    logear_error("No se pudo recibir syscall");
                    break;
                }

                logear_info("PID recibido: %u", pid);
                logear_info("Syscall recibida: %s", syscall_completa);

                logear_info("## (%u) - Solicitó syscall: %s",pid, syscall_completa);

                free(syscall_completa);

                break;
            }
            default: {
                logear_error("Operacion desconocida recibida del kernel memory");
                break;
            }
        }
    }

    return NULL;
}


void guardar_nuevo_en_new(char* path) {
    t_pcb* nuevo_proceso = crear_pcb(path, 1);

    if (nuevo_proceso == NULL) {
        logear_error("Error al crear el PCB del nuevo proceso");
        return;
    }

    pthread_mutex_lock(&mutex_new);
    queue_push(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_new);

    sem_post(&sem_procesos_en_new);

    logear_info("Nuevo proceso agregado a la cola de NEW: %s", path);
}