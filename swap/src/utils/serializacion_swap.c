#include "serializacion_swap.h"

void enviar_swap_info(int socket, uint32_t block_size, uint32_t tamanio_total)
{
    t_paquete* paquete = crear_paquete(OP_SWAP_INFO);

    agregar_a_paquete(paquete, &block_size, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio_total, sizeof(uint32_t));

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_swap_info(int socket, uint32_t* block_size, uint32_t* tamanio_total)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if (buffer == NULL) return;

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(block_size, (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(tamanio_total, (char*)buffer + desplazamiento, tamanio);

    free(buffer);
}

void enviar_swap_write_block(int socket, uint32_t nro_bloque, void* datos, uint32_t tamanio)
{
    t_paquete* paquete = crear_paquete(OP_SWAP_BLOCK_WR);

    agregar_a_paquete(paquete, &nro_bloque, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t));
    agregar_a_paquete(paquete, datos, tamanio);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_swap_write_block(int socket, uint32_t* nro_bloque, void** datos, uint32_t* tamanio)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if (buffer == NULL) {
        *datos = NULL;
        return;
    }

    int desplazamiento = 0;
    int tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(nro_bloque, (char*)buffer + desplazamiento, tamanio_campo);
    desplazamiento += tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(tamanio, (char*)buffer + desplazamiento, tamanio_campo);
    desplazamiento += tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *datos = malloc(*tamanio);
    memcpy(*datos, (char*)buffer + desplazamiento, *tamanio);

    free(buffer);
}

void enviar_swap_read_block(int socket, uint32_t nro_bloque)
{
    t_paquete* paquete = crear_paquete(OP_SWAP_BLOCK_RD);

    agregar_a_paquete(paquete, &nro_bloque, sizeof(uint32_t));

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

uint32_t recibir_swap_read_block(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;
    uint32_t nro_bloque = 0;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(&nro_bloque, (char*)buffer + desplazamiento, tamanio);

    free(buffer);

    return nro_bloque;
}

void enviar_swap_read_response(int socket, void* datos, uint32_t tamanio)
{
    t_paquete* paquete = crear_paquete(OP_SWAP_BLOCK_RD);

    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t));
    agregar_a_paquete(paquete, datos, tamanio);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void* recibir_swap_read_response(int socket, uint32_t* tamanio)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if (buffer == NULL) return NULL;

    int desplazamiento = 0;
    int tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(tamanio, (char*)buffer + desplazamiento, tamanio_campo);
    desplazamiento += tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    void* datos = malloc(*tamanio);
    memcpy(datos, (char*)buffer + desplazamiento, *tamanio);

    free(buffer);

    return datos;
}
