#include "swap.h"

FILE* archivo_swap = NULL;
uint32_t swap_block_size = 0;
uint32_t swap_file_size = 0;
pthread_mutex_t mutex_swap = PTHREAD_MUTEX_INITIALIZER;

bool inicializar_archivo_swap(char* path, uint32_t tamanio, uint32_t block_size) {
    archivo_swap = fopen(path, "wb+");

    if (archivo_swap == NULL) {
        logear_error("No se pudo abrir/crear el archivo de SWAP en %s", path);
        return false;
    }

    // Reservamos el tamaño total en disco escribiendo ceros.
    void* ceros = calloc(1, tamanio);
    fwrite(ceros, 1, tamanio, archivo_swap);
    fflush(archivo_swap);
    free(ceros);

    swap_file_size = tamanio;
    swap_block_size = block_size;

    logear_info("Archivo de SWAP inicializado - Tamaño: %u bytes - Bloque: %u bytes", tamanio, block_size);
    return true;
}

bool bloque_valido(uint32_t nro_bloque, uint32_t tamanio) {
    uint32_t cantidad_bloques = swap_file_size / swap_block_size;

    if (nro_bloque >= cantidad_bloques) {
        logear_error("Bloque %u fuera de rango (hay %u bloques)", nro_bloque, cantidad_bloques);
        return false;
    }

    if (tamanio > swap_block_size) {
        logear_error("Tamaño %u excede el tamaño de bloque (%u)", tamanio, swap_block_size);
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

    logear_info("## Escritura del bloque: %u", nro_bloque);
}

void* leer_bloque(uint32_t nro_bloque, uint32_t* tamanio) {
    if (!bloque_valido(nro_bloque, swap_block_size)) return NULL;

    void* buffer = malloc(swap_block_size);
    if (buffer == NULL) {
        logear_error("No se pudo reservar memoria para leer el bloque %u", nro_bloque);
        return NULL;
    }

    pthread_mutex_lock(&mutex_swap);

    long offset = (long) nro_bloque * swap_block_size;
    fseek(archivo_swap, offset, SEEK_SET);
    fread(buffer, 1, swap_block_size, archivo_swap);

    pthread_mutex_unlock(&mutex_swap);

    *tamanio = swap_block_size;

    logear_info("## Lectura del bloque: %u", nro_bloque);
    return buffer;
}
