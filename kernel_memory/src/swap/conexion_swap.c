#include "conexion_swap.h"

t_conexion_swap conexion_swap;

void inicializar_conexion_swap(void) {
    conexion_swap.socket = -1;
    conexion_swap.block_size = 0;
    conexion_swap.tamanio_total = 0;
    conexion_swap.conectado = false;
    pthread_mutex_init(&conexion_swap.mutex, NULL);
}

void atender_conexion_swap(int socket) {
    int op = recibir_operacion(socket);
    if (op != OP_SWAP_INFO) {
        log_error(logger, "SWAP: se esperaba OP_SWAP_INFO al conectar y se recibió %d", op);
        close(socket);
        return;
    }

    uint32_t block_size = 0;
    uint32_t tamanio_total = 0;
    recibir_swap_info(socket, &block_size, &tamanio_total);

    pthread_mutex_lock(&conexion_swap.mutex);
    conexion_swap.socket = socket;
    conexion_swap.block_size = block_size;
    conexion_swap.tamanio_total = tamanio_total;
    conexion_swap.conectado = true;
    pthread_mutex_unlock(&conexion_swap.mutex);

    log_info(logger, "## Módulo SWAP conectado - Block size: %u - Tamaño total: %u",
             block_size, tamanio_total);
}

bool hay_swap_conectado(void) {
    return conexion_swap.conectado;
}

uint32_t cantidad_bloques_swap(void) {
    if (conexion_swap.block_size == 0) return 0;
    return conexion_swap.tamanio_total / conexion_swap.block_size;
}

bool escribir_bloque_swap(uint32_t nro_bloque, void* datos, uint32_t tamanio) {
    if (!conexion_swap.conectado){
        log_error(logger, "SWAP no conectado: no se puede escribir el bloque %u", nro_bloque);
        return false;
    }

    pthread_mutex_lock(&conexion_swap.mutex);

    enviar_swap_write_block(conexion_swap.socket, nro_bloque, datos, tamanio);
    bool ok = recibir_ok(conexion_swap.socket);

    pthread_mutex_unlock(&conexion_swap.mutex);

    if (!ok)
        log_error(logger, "SWAP: la escritura del bloque %u no fue confirmada", nro_bloque);

    return ok;
}

void* leer_bloque_swap(uint32_t nro_bloque, uint32_t* tamanio) {
    if (!conexion_swap.conectado){
        log_error(logger, "SWAP no conectado: no se puede leer el bloque %u", nro_bloque);
        return NULL;
    }

    pthread_mutex_lock(&conexion_swap.mutex);

    enviar_swap_read_block(conexion_swap.socket, nro_bloque);

    int op = recibir_operacion(conexion_swap.socket);
    if (op != OP_SWAP_BLOCK_RD) {
        pthread_mutex_unlock(&conexion_swap.mutex);
        log_error(logger, "SWAP: se esperaba respuesta de lectura del bloque %u y se recibió %d",
                  nro_bloque, op);
        return NULL;
    }

    void* datos = recibir_swap_read_response(conexion_swap.socket, tamanio);

    pthread_mutex_unlock(&conexion_swap.mutex);

    return datos;
}
