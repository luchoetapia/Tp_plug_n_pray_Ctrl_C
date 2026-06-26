#include "conexiones/conexion_ker_mem.h"

int conectar_a_kernel_memory(char* ip, char* puerto) {
    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        logear_error("Fallo al conectar con el Kernel Memory");
        return -1;
    }

    enviar_identificacion_modulo(conexion, MODULO_SWAP);
    logear_info("## Conectado a Kernel Memory");

    // Al iniciar, informamos al Kernel Memory el tamaño de bloque y el total.
    enviar_swap_info(conexion, swap_block_size, swap_file_size);

    return conexion;
}

void atender_kernel_memory(int socket_kernel) {
    while (1) {
        int cod_op = recibir_operacion(socket_kernel);

        if (cod_op == -1) {
            logear_error("Kernel Memory se desconecto");
            break;
        }

        switch (cod_op) {
            case OP_SWAP_BLOCK_WR: {
                uint32_t nro_bloque = 0, tamanio = 0;
                void* datos = NULL;

                recibir_swap_write_block(socket_kernel, &nro_bloque, &datos, &tamanio);

                if (datos != NULL) {
                    escribir_bloque(nro_bloque, datos, tamanio);
                    enviar_ok(socket_kernel);
                    free(datos);
                }
                break;
            }

            case OP_SWAP_BLOCK_RD: {
                uint32_t nro_bloque = recibir_swap_read_block(socket_kernel);

                uint32_t tamanio = 0;
                void* datos = leer_bloque(nro_bloque, &tamanio);

                if (datos != NULL) {
                    enviar_swap_read_response(socket_kernel, datos, tamanio);
                    free(datos);
                }
                break;
            }

            default:
                logear_error("Operacion desconocida recibida del Kernel Memory: %d", cod_op);
                break;
        }
    }
}
