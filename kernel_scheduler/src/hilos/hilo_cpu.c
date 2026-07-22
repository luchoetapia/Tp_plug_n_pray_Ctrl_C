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

            // Desalojo confirmado: el CPU devuelve el PID interrumpido junto con
            // el motivo (quantum / prioridad / compactacion) y recien aca el
            // scheduler lo saca de EXEC y despacha el siguiente.
            case OP_FIN_QUANTUM: {
                uint32_t pid;
                t_motivo_desalojo motivo;
                recibir_proceso_fin_quantum(conexion_cpu, &pid, &motivo);

                // Por prioridad ya se logueo el motivo completo en
                // intentar_desalojo_por_prioridad(); por compactacion no corresponde
                // este log. Solo el desalojo por quantum se loguea aca.
                if (motivo == MOTIVO_DESALOJO_QUANTUM)
                    logear_info("## (%u) - Desalojado por fin de quantum", pid);

                liberar_cpu(&conexion_cpu);
                exec_a_ready(pid);
                ready_a_exec();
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