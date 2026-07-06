#include "memoria_cpu.h"

#include <string.h>

#include "main.h"

static bool inicio_global_de_stick(t_memory_stick_conexion* stick_objetivo, uint32_t* inicio_global)
{
    if (stick_objetivo == NULL || inicio_global == NULL) {
        return false;
    }

    pthread_mutex_lock(&mutex_memory_sticks);

    uint32_t inicio = 0;
    bool encontrado = false;

    for (int i = 0; i < list_size(memory_sticks); i++) {
        t_memory_stick_conexion* stick = list_get(memory_sticks, i);

        if (stick == stick_objetivo) {
            encontrado = true;
            break;
        }

        inicio += stick->tamanio;
    }

    pthread_mutex_unlock(&mutex_memory_sticks);

    if (!encontrado) {
        return false;
    }

    *inicio_global = inicio;
    return true;
}

t_memory_stick_conexion* buscar_memory_stick(uint32_t dir_fisica)
{
    pthread_mutex_lock(&mutex_memory_sticks);

    uint32_t inicio = 0;
    t_memory_stick_conexion* encontrado = NULL;

    for (int i = 0; i < list_size(memory_sticks); i++) {
        t_memory_stick_conexion* stick = list_get(memory_sticks, i);
        uint32_t fin = inicio + stick->tamanio;

        if (dir_fisica >= inicio && dir_fisica < fin) {
            encontrado = stick;
            break;
        }

        inicio = fin;
    }

    pthread_mutex_unlock(&mutex_memory_sticks);

    return encontrado;
}

uint32_t obtener_offset_stick(t_memory_stick_conexion* stick, uint32_t dir_fisica)
{
    uint32_t inicio_global = 0;

    if (!inicio_global_de_stick(stick, &inicio_global)) {
        return 0;
    }

    return dir_fisica - inicio_global;
}

uint32_t bytes_hasta_fin_stick(t_memory_stick_conexion* stick, uint32_t dir_fisica)
{
    if (stick == NULL) {
        return 0;
    }

    uint32_t offset = obtener_offset_stick(stick, dir_fisica);
    return stick->tamanio - offset;
}

bool cpu_leer_memoria(uint32_t dir_fisica, void* destino, uint32_t tamanio)
{
    if (destino == NULL || tamanio == 0) {
        return false;
    }

    uint32_t bytes_restantes = tamanio;
    uint32_t desplazamiento_destino = 0;

    while (bytes_restantes > 0) {
        t_memory_stick_conexion* stick = buscar_memory_stick(dir_fisica);
        if (stick == NULL) {
            return false;
        }

        uint32_t bytes_disponibles = bytes_hasta_fin_stick(stick, dir_fisica);
        uint32_t bytes_a_leer = bytes_restantes < bytes_disponibles ? bytes_restantes : bytes_disponibles;
        uint32_t offset = obtener_offset_stick(stick, dir_fisica);

        enviar_read_memory_stick(stick->socket, offset, bytes_a_leer);

        // El stick responde [OP_MEM_READ][size][stream]. Hay que consumir el opcode
        // ANTES de leer la respuesta; si no, recibir_buffer toma el opcode como
        // "size" y recv(MSG_WAITALL) se cuelga esperando bytes que no llegan.
        int op = recibir_operacion(stick->socket);
        if (op != OP_MEM_READ) {
            log_error(logger, "Lectura: respuesta inesperada del Memory Stick: %d", op);
            return false;
        }

        uint32_t tamanio_parcial = 0;
        void* datos_parciales = recibir_respuesta_read_memory_stick(stick->socket, &tamanio_parcial);
        if (datos_parciales == NULL || tamanio_parcial != bytes_a_leer) {
            free(datos_parciales);
            return false;
        }

        memcpy((char*)destino + desplazamiento_destino, datos_parciales, bytes_a_leer);
        free(datos_parciales);

        log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Tamaño: %u",
                 pid, dir_fisica, bytes_a_leer);

        bytes_restantes -= bytes_a_leer;
        dir_fisica += bytes_a_leer;
        desplazamiento_destino += bytes_a_leer;
    }

    return true;
}

bool cpu_escribir_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio)
{
    if (datos == NULL || tamanio == 0) {
        return false;
    }

    uint32_t bytes_restantes = tamanio;
    uint32_t desplazamiento_origen = 0;

    while (bytes_restantes > 0) {
        t_memory_stick_conexion* stick = buscar_memory_stick(dir_fisica);
        if (stick == NULL) {
            return false;
        }

        uint32_t bytes_disponibles = bytes_hasta_fin_stick(stick, dir_fisica);
        uint32_t bytes_a_escribir = bytes_restantes < bytes_disponibles ? bytes_restantes : bytes_disponibles;
        uint32_t offset = obtener_offset_stick(stick, dir_fisica);

        enviar_write_memory_stick(stick->socket, offset, (char*)datos + desplazamiento_origen, bytes_a_escribir);

        if (!recibir_ok(stick->socket)) {
            return false;
        }

        log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Tamaño: %u",
                 pid, dir_fisica, bytes_a_escribir);

        bytes_restantes -= bytes_a_escribir;
        dir_fisica += bytes_a_escribir;
        desplazamiento_origen += bytes_a_escribir;
    }

    return true;
}