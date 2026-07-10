#include <hilos/hilo_cpu.h>

void hilo_cpu(int conexion_cpu, char* id_cpu) {
    logear_info("## CPU %s Conectada", id_cpu != NULL ? id_cpu : "?");
    agregar_cpu_nuevo(&conexion_cpu);
    ready_a_exec();

    while (1) {
        int codigo_operacion = recibir_operacion(conexion_cpu);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del CPU");
            break;
        }

        switch (codigo_operacion) {
            //manejo de syscall que manda cpu
            case OP_SYSCALL: {
                uint32_t pid;
                char* syscall_completa;

                recibir_syscall(conexion_cpu, &pid, &syscall_completa);


                if (syscall_completa == NULL) {
                    logear_error("No se pudo recibir syscall");
                    break;
                }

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
                logear_error("Operacion desconocida recibida de CPU");
                break;
            }
        }
    }

    return;
}

void* solicitud_proceso_nuevo(void* arg) {
    char* path = (char*) arg;

    nuevo_proceso(path, 1);
    new_a_ready();
    ready_a_exec();

    free(path);
    return NULL;
}