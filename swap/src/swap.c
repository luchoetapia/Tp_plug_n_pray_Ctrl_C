#include "swap.h"

FILE* archivo_swap = NULL;
uint32_t swap_block_size = 0;
uint32_t swap_file_size = 0;
pthread_mutex_t mutex_swap = PTHREAD_MUTEX_INITIALIZER;

bool inicializar_archivo_swap(char* path, uint32_t tamanio, uint32_t block_size) {
    // "wb+" crea el archivo (o lo trunca si existe). El enunciado indica que
    // se asume siempre libre, por lo que no hace falta limpiarlo explicitamente.
    archivo_swap = fopen(path, "wb+");

    if (archivo_swap == NULL) {
        log_error(logger, "No se pudo abrir/crear el archivo de SWAP en %s", path);
        return false;
    }

    // Reservamos el tamaño total en disco escribiendo ceros.
    void* ceros = calloc(1, tamanio);
    fwrite(ceros, 1, tamanio, archivo_swap);
    fflush(archivo_swap);
    free(ceros);

    swap_file_size = tamanio;
    swap_block_size = block_size;

    log_info(logger, "Archivo de SWAP inicializado - Tamaño: %u bytes - Bloque: %u bytes", tamanio, block_size);
    return true;
}

// Valida que el bloque exista dentro del archivo. KM administra el SWAP, asi
// que un bloque fuera de rango solo puede ser un bug: lo logueamos y cortamos.
static bool bloque_valido(uint32_t nro_bloque, uint32_t tamanio) {
    uint32_t cantidad_bloques = swap_file_size / swap_block_size;

    if (nro_bloque >= cantidad_bloques) {
        log_error(logger, "Bloque %u fuera de rango (hay %u bloques)", nro_bloque, cantidad_bloques);
        return false;
    }

    if (tamanio > swap_block_size) {
        log_error(logger, "Tamaño %u excede el tamaño de bloque (%u)", tamanio, swap_block_size);
        return false;
    }

    return true;
}

void escribir_bloque(uint32_t nro_bloque, void* datos, uint32_t tamanio) {
    if (!bloque_valido(nro_bloque, tamanio)) return;

    pthread_mutex_lock(&mutex_swap);

    long offset = (long) nro_bloque * swap_block_size;
    fseek(archivo_swap, offset, SEEK_SET);
    fwrite(datos, 1, tamanio, archivo_swap);
    fflush(archivo_swap);

    pthread_mutex_unlock(&mutex_swap);

    log_info(logger, "## Escritura del bloque: %u", nro_bloque);
}

void* leer_bloque(uint32_t nro_bloque, uint32_t* tamanio) {
    if (!bloque_valido(nro_bloque, swap_block_size)) return NULL;

    void* buffer = malloc(swap_block_size);
    if (buffer == NULL) {
        log_error(logger, "No se pudo reservar memoria para leer el bloque %u", nro_bloque);
        return NULL;
    }

    pthread_mutex_lock(&mutex_swap);

    long offset = (long) nro_bloque * swap_block_size;
    fseek(archivo_swap, offset, SEEK_SET);
    fread(buffer, 1, swap_block_size, archivo_swap);

    pthread_mutex_unlock(&mutex_swap);

    *tamanio = swap_block_size;

    log_info(logger, "## Lectura del bloque: %u", nro_bloque);
    return buffer;
}

void atender_kernel_memory(int socket_kernel) {
    while (1) {
        int cod_op = recibir_operacion(socket_kernel);

        if (cod_op == -1) {
            log_error(logger, "Kernel Memory se desconecto");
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
                log_warning(logger, "Operacion desconocida recibida del Kernel Memory: %d", cod_op);
                break;
        }
    }
}
