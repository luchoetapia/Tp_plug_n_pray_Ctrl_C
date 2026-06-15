#include <hilos/hilo_cpu.h>

void hilo_cpu(int conexion_cpu) {
    logear_info("CPU %d Conectada", conexion_cpu);
    agregar_cpu_nuevo(&conexion_cpu);
    ready_a_exec();

    while (1) {
        int codigo_operacion = recibir_operacion(conexion_cpu);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del CPU");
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

                pthread_t thread;
                pthread_create(&thread, NULL, (void*) solicitud_proceso_nuevo, path);
                pthread_detach(thread);
                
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

                params_manejo_syscall* params = malloc(sizeof(params_manejo_syscall));
                params -> pid = pid;
                params -> socket = conexion_cpu;
                params -> syscall_string = syscall_completa;

                pthread_t pthread;
                pthread_create(&pthread, NULL, (void*) manejo_syscall, params);
                pthread_detach(pthread);

                break;
            }

            default: {
                logear_error("Operacion desconocida recibida del kernel memory");
                break;
            }
        }
    }

    return;
}

void* solicitud_proceso_nuevo(void* arg) {
    char* path = (char*) arg;

    // Crea el PCB y lo encola en NEW
    nuevo_proceso(path, 1);

    // Largo plazo: NEW -> READY (new_a_ready ya le pide la creacion al Kernel Memory)
    new_a_ready();

    // Intenta pasar el nuevo proceso a ejecutar si hay alguna CPU libre
    ready_a_exec();

    free(path);
    return NULL;
}

void solicitud_fin_proceso(void* arg) {
    uint32_t pid = *(uint32_t*) arg;
    exec_a_exit(pid);
    finalizar_proceso(pid);
}