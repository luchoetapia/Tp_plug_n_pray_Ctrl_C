#include <hilos/hilo_cpu.h>

void hilo_cpu(int* conexion_cpu) {
    logear_info("CPU %d Conectada", *conexion_cpu);
    agregar_cpu_nuevo(conexion_cpu);
    ready_a_exec();

    while (1) {
        int codigo_operacion = recibir_operacion(*conexion_cpu);

        if (codigo_operacion == -1) {
            logear_error("Error al recibir la operacion del kernel memory");
            break;
        }

        switch (codigo_operacion) {
            case OP_CREAR_PROCESO: {
                char* path = recibir_string(*conexion_cpu);
                logear_info("Recibido pedido para crear proceso: %s", path);

                if (path == NULL) {
                    logear_error("Error al recibir el path del proceso a crear");
                    break;
                }

                pthread_t thread;
                pthread_create(&thread, NULL, (void*) solicitud_proceso_nuevo, path);
                pthread_detach(thread);
                
                free(path);
                break;
            }
            
            //manejo de syscall que manda cpu
            case OP_SYSCALL: {
                logear_info("SCHEDULER RECIBIO OP_SYSCALL\n");

                uint32_t pid;
                char* syscall_completa;

                recibir_syscall(*conexion_cpu, &pid, &syscall_completa);


                if (syscall_completa == NULL) {
                    logear_error("No se pudo recibir syscall");
                    break;
                }

                logear_info("PID recibido: %u", pid);
                logear_info("Syscall recibida: %s", syscall_completa);

                logear_info("## (%u) - Solicitó syscall: %s",pid, syscall_completa);

                params_manejo_syscall* params = malloc(sizeof(params_manejo_syscall));
                params -> pid = pid;
                params -> syscall_string = syscall_completa;

                pthread_t pthread;
                pthread_create(&pthread, NULL, (void*) manejo_syscall, params);
                pthread_detach(pthread);

                free(syscall_completa);

                break;
            }

            // case OP_IO_SLEEP: {
            //     int size;
            //     void* buffer = recibir_buffer(&size, *conexion_cpu);

            //     if (buffer == NULL) break;

            //     uint32_t* pid = malloc(sizeof(uint32_t));
            //     int* sleep_time = malloc(sizeof(int));
            //     int desplazamiento = 0;

            //     memcpy(&pid, buffer + desplazamiento, sizeof(uint32_t));
            //     desplazamiento += sizeof(uint32_t);

            //     memcpy(&sleep_time, buffer + desplazamiento, sizeof(int));
                
            //     pasar_de_exec_a_bloq(*pid);
            //     agregar_io_sleep(*pid, *sleep_time);

            //     free(pid);
            //     free(sleep_time);

            //     break;
            // }

            // case OP_IO_STDIN: {
            //     int size;
            //     void* buffer = recibir_buffer(&size, *conexion_cpu);

            //     if (buffer == NULL) break;

            //     uint32_t* pid = malloc(sizeof(uint32_t));
            //     int* total_size = malloc(sizeof(int));
            //     uint32_t* direccion = malloc(sizeof(uint32_t));
            //     int desplazamiento = 0;

            //     memcpy(&pid, buffer + desplazamiento, sizeof(uint32_t));
            //     desplazamiento += sizeof(uint32_t);

            //     memcpy(&total_size, buffer + desplazamiento, sizeof(int));
            //     desplazamiento += sizeof(int);

            //     memcpy(&direccion, buffer + desplazamiento, sizeof(uint32_t));
                
            //     pasar_de_exec_a_bloq(*pid);
            //     agregar_io_stdin(*pid, *direccion, *total_size);

            //     free(pid);
            //     free(total_size);
            //     free(direccion);

            //     break;
            // }

            // case OP_IO_STDOUT: {
            //     int size;
            //     void* buffer = recibir_buffer(&size, *conexion_cpu);

            //     if (buffer == NULL) break;

            //     uint32_t* pid = malloc(sizeof(uint32_t));
            //     int* total_size = malloc(sizeof(int));
            //     uint32_t* direccion = malloc(sizeof(uint32_t));
            //     int desplazamiento = 0;

            //     memcpy(&pid, buffer + desplazamiento, sizeof(uint32_t));
            //     desplazamiento += sizeof(uint32_t);

            //     memcpy(&total_size, buffer + desplazamiento, sizeof(int));
            //     desplazamiento += sizeof(int);

            //     memcpy(&direccion, buffer + desplazamiento, sizeof(uint32_t));
                
            //     pasar_de_exec_a_bloq(*pid);
            //     agregar_io_stdout(*pid, *direccion, *total_size);

            //     free(pid);
            //     free(total_size);
            //     free(direccion);

            //     break;
            // }

            default: {
                logear_error("Operacion desconocida recibida del kernel memory");
                break;
            }
        }
    }

    free(conexion_cpu);
    return;
}

void* solicitud_proceso_nuevo(void* arg) {
    char* path = (char*) arg;
    uint32_t pid = nuevo_proceso(path, 1);
    solicitar_creacion_a_ker_mem(pid, path);
    
    return NULL;
}

void solicitud_fin_proceso(void* arg) {
    uint32_t pid = *(uint32_t*) arg;
    exec_a_exit(pid);
    finalizar_proceso(pid);
}