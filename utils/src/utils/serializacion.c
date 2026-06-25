#include "serializacion.h"

/* =========================
 * Helpers internos
 * ========================= */

static int enviar_todo(int socket, void *buffer, size_t length)
{
    size_t total_enviado = 0;
    ssize_t bytes_enviados;

    while (total_enviado < length)
    {
        bytes_enviados = send(socket,
                              buffer + total_enviado,
                              length - total_enviado,
                              0);

        if (bytes_enviados <= 0)
        {
            return -1;
        }

        total_enviado += bytes_enviados;
    }

    return 0;
}

static int recibir_todo(int socket, void *buffer, size_t length)
{
    size_t total_recibido = 0;
    ssize_t bytes_recibidos;

    while (total_recibido < length)
    {
        bytes_recibidos = recv(socket,
                               buffer + total_recibido,
                               length - total_recibido,
                               MSG_WAITALL);

        if (bytes_recibidos <= 0)
        {
            return -1;
        }

        total_recibido += bytes_recibidos;
    }

    return 0;
}

/* =========================
 * Funciones genéricas
 * ========================= */

t_paquete *crear_paquete(op_code codigo)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (paquete == NULL)
    {
        return NULL;
    }

    paquete->codigo_operacion = codigo;
    paquete->size = 0;
    paquete->stream = NULL;

    return paquete;
}

void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio)
{
    if (paquete == NULL || valor == NULL || tamanio <= 0)
    {
        return;
    }

    paquete->stream = realloc(paquete->stream, paquete->size + sizeof(int) + tamanio);
    if (paquete->stream == NULL)
    {
        paquete->size = 0;
        return;
    }

    int desplazamiento = paquete->size;

    memcpy(paquete->stream + desplazamiento, &tamanio, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->stream + desplazamiento, valor, tamanio);

    paquete->size += sizeof(int) + tamanio;
}

void enviar_paquete(t_paquete *paquete, int socket)
{
    if (paquete == NULL)
    {
        return;
    }

    int bytes_totales = sizeof(int) + sizeof(int) + paquete->size;
    void *buffer = malloc(bytes_totales);

    if (buffer == NULL)
    {
        return;
    }

    int desplazamiento = 0;

    memcpy(buffer + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(buffer + desplazamiento, &(paquete->size), sizeof(int));
    desplazamiento += sizeof(int);

    if (paquete->size > 0 && paquete->stream != NULL)
    {
        memcpy(buffer + desplazamiento, paquete->stream, paquete->size);
    }

    enviar_todo(socket, buffer, bytes_totales);

    free(buffer);
}

void eliminar_paquete(t_paquete *paquete)
{
    if (paquete == NULL)
    {
        return;
    }

    free(paquete->stream);
    free(paquete);
}

int recibir_operacion(int socket)
{
    int cod_op;

    if (recibir_todo(socket, &cod_op, sizeof(int)) == -1)
    {
        close(socket);
        return -1;
    }

    return cod_op;
}

void *recibir_buffer(int *size, int socket)
{
    void *buffer;

    if (recibir_todo(socket, size, sizeof(int)) == -1)
    {
        close(socket);
        return NULL;
    }

    buffer = malloc(*size);
    if (buffer == NULL)
    {
        return NULL;
    }

    if (recibir_todo(socket, buffer, *size) == -1)
    {
        free(buffer);
        close(socket);
        return NULL;
    }

    return buffer;
}

/* =========================
 * Envíos concretos
 * ========================= */

void enviar_handshake(int socket, char *nombre)
{
    t_paquete *paquete = crear_paquete(OP_HANDSHAKE);
    if (paquete == NULL)
    {
        return;
    }

    int largo = strlen(nombre) + 1;
    agregar_a_paquete(paquete, nombre, largo);
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void enviar_mensaje(int socket, char *mensaje)
{
    t_paquete *paquete = crear_paquete(OP_MENSAJE);
    if (paquete == NULL)
    {
        return;
    }

    int largo = strlen(mensaje) + 1;
    agregar_a_paquete(paquete, mensaje, largo);
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void enviar_identificacion_modulo(int socket, t_modulo modulo)
{
    t_paquete *paquete = crear_paquete(OP_IDENTIFICACION_MODULO);
    if (paquete == NULL)
    {
        return;
    }

    agregar_a_paquete(paquete, &modulo, sizeof(t_modulo));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

/* =========================
 * Recepciones concretas
 * ========================= */

char *recibir_string(int socket)
{
    int size = 0;
    void *buffer = recibir_buffer(&size, socket);

    if (buffer == NULL)
    {
        return NULL;
    }

    int tamanio_string;
    memcpy(&tamanio_string, buffer, sizeof(int));

    char *string = malloc(tamanio_string);
    if (string == NULL)
    {
        free(buffer);
        return NULL;
    }

    memcpy(string, buffer + sizeof(int), tamanio_string);
    free(buffer);

    return string;
}

t_modulo recibir_modulo(int socket)
{
    int size = 0;
    void *buffer = recibir_buffer(&size, socket);
    t_modulo modulo = 0;

    if (buffer == NULL)
    {
        return modulo;
    }

    int tamanio_dato;
    memcpy(&tamanio_dato, buffer, sizeof(int));

    if (tamanio_dato == sizeof(t_modulo))
    {
        memcpy(&modulo, buffer + sizeof(int), sizeof(t_modulo));
    }

    free(buffer);
    return modulo;
}

void enviar_info_memory_stick(int socket, char *ip, char *puerto, uint32_t tamanio)
{
    t_paquete *paquete = crear_paquete(OP_NUEVO_MEMORY_STICK);

    agregar_a_paquete(paquete, ip, strlen(ip) + 1);
    agregar_a_paquete(paquete, puerto, strlen(puerto) + 1);
    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t));

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_info_memory_stick(int socket, char **ip, char **puerto, uint32_t *tamanio)
{
    int size = 0;
    void *buffer = recibir_buffer(&size, socket);

    if (buffer == NULL)
    {
        *ip = NULL;
        *puerto = NULL;
        return;
    }

    int desplazamiento = 0;

    int tamanio_ip;
    memcpy(&tamanio_ip, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *ip = malloc(tamanio_ip);
    memcpy(*ip, (char*)buffer + desplazamiento, tamanio_ip);
    desplazamiento += tamanio_ip;

    int tamanio_puerto;
    memcpy(&tamanio_puerto, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *puerto = malloc(tamanio_puerto);
    memcpy(*puerto, (char*)buffer + desplazamiento, tamanio_puerto);
    desplazamiento += tamanio_puerto;

    int tamanio_dato;
    memcpy(&tamanio_dato, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(tamanio, (char*)buffer + desplazamiento, tamanio_dato);

    free(buffer);
}

void enviar_pedido_instruccion(int socket, uint32_t pid, int pc)
{
    t_paquete *paquete = crear_paquete(OP_PEDIR_INSTRUCCION);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &pc, sizeof(int));

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_pedido_instruccion(int socket, uint32_t *pid, int *pc)
{
    int size;
    void *buffer = recibir_buffer(&size, socket);

    if (buffer == NULL)
        return;

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pc, (char*)buffer + desplazamiento, tamanio);

    free(buffer);
}

void enviar_instruccion(int socket, char *instruccion)
{
    t_paquete *paquete = crear_paquete(OP_INSTRUCCION);

    agregar_a_paquete(paquete, instruccion, strlen(instruccion) + 1);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

char *recibir_instruccion(int socket)
{
    int size;
    void *buffer = recibir_buffer(&size, socket);

    if (buffer == NULL)
        return NULL;

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    char *instruccion = malloc(tamanio);

    memcpy(instruccion, (char*)buffer + desplazamiento, tamanio);

    free(buffer);

    return instruccion;
}

void recibir_buffer_dummy(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    free(buffer);
}

void enviar_ok(int socket)
{
    t_paquete* paquete = crear_paquete(OP_OK);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

bool recibir_ok(int socket) //para evitar problemas con el malloc y size si éste último es igual a 0
{
    int op = recibir_operacion(socket);

    if(op != OP_OK) return false;

    int size;
    void* buffer = recibir_buffer(&size, socket);

    free(buffer);

    return size == 0;
}

void enviar_error(int socket)
{
    t_paquete* paquete = crear_paquete(OP_ERROR);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void enviar_crear_proceso(int socket, uint32_t pid, char* path)
{
    t_paquete* paquete = crear_paquete(OP_CREAR_PROCESO);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    int tamanio_path = strlen(path) + 1;
    agregar_a_paquete(paquete, path, tamanio_path);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void recibir_crear_proceso(int socket, uint32_t *pid, char** path)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    if (buffer == NULL)
    {
        *path = NULL;
        return;
    }

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *path = malloc(tamanio);

    memcpy(*path, (char*)buffer + desplazamiento, tamanio);

    free(buffer);
}

void enviar_check_memoria(int socket, uint32_t pid)
{
    t_paquete* paquete = crear_paquete(OP_MEM_CHECK);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void recibir_check_memoria(int socket, uint32_t *pid)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(pid, (char*)buffer + desplazamiento, tamanio);

    free(buffer);
}

void enviar_respuesta_memoria(int socket, bool ok)
{
    t_paquete* paquete = crear_paquete(OP_MEM_RESPUESTA);

    int valor = ok ? 1 : 0;

    agregar_a_paquete(paquete, &valor, sizeof(int));

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

int recibir_respuesta_memoria(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;
    int valor;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&valor, (char*)buffer + desplazamiento, tamanio);

    free(buffer);

    return valor;
}

void enviar_pedido_contexto(int socket, uint32_t pid)
{
    t_paquete* paquete = crear_paquete(OP_CONTEXTO_EJECUCION);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

uint32_t recibir_pedido_contexto(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;
    uint32_t pid;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&pid, (char*)buffer + desplazamiento, tamanio);

    free(buffer);

    return pid;
}

void enviar_contexto(int socket, t_contexto_ejecucion* contexto)
{
    t_paquete* paquete = crear_paquete(OP_ACTUALIZAR_CONTEXTO);

    agregar_a_paquete(paquete, &(contexto->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(contexto->registros), sizeof(t_registros_cpu));

    int cantidad_segmentos = list_size(contexto->tabla_segmentos);
    agregar_a_paquete(paquete, &cantidad_segmentos, sizeof(int));

    for(int i = 0; i < cantidad_segmentos; i++)
    {
        t_segmento* segmento = list_get(contexto->tabla_segmentos, i);

        agregar_a_paquete(paquete, &(segmento->id_segmento), sizeof(uint32_t));
        agregar_a_paquete(paquete, &(segmento->base), sizeof(uint32_t));
        agregar_a_paquete(paquete, &(segmento->limite), sizeof(uint32_t));
    }

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

t_contexto_ejecucion* recibir_contexto(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;

    t_contexto_ejecucion* contexto = malloc(sizeof(t_contexto_ejecucion));

    contexto->tabla_segmentos = list_create();

    // PID
    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&(contexto->pid), (char*)buffer + desplazamiento,tamanio);
    desplazamiento += tamanio;

    // REGISTROS
    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&(contexto->registros), (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    // CANTIDAD SEGMENTOS
    int cantidad_segmentos;
    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&cantidad_segmentos, (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    // SEGMENTOS
    for(int i = 0; i < cantidad_segmentos; i++)
    {
        t_segmento* segmento = malloc(sizeof(t_segmento));

        memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        memcpy(&(segmento->id_segmento), (char*)buffer + desplazamiento, tamanio);
        desplazamiento += tamanio;

        memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        memcpy(&(segmento->base), (char*)buffer + desplazamiento, tamanio);
        desplazamiento += tamanio;

        memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        memcpy(&(segmento->limite), (char*)buffer + desplazamiento, tamanio);
        desplazamiento += tamanio;

        list_add(contexto->tabla_segmentos, segmento);
    }

    free(buffer);

    return contexto;
}

void enviar_pid(int socket, uint32_t pid)
{
    t_paquete* paquete = crear_paquete(OP_ENVIAR_PID);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

uint32_t recibir_pid(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;
    uint32_t pid;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&pid, (char*)buffer + desplazamiento, tamanio);

    free(buffer);

    return pid;
}
void enviar_syscall(int socket, uint32_t pid, char* syscall_completa) {
    t_paquete* paquete = crear_paquete(OP_SYSCALL);

    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, syscall_completa, strlen(syscall_completa) + 1);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_syscall(int socket, uint32_t* pid, char** syscall_completa) {
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(pid, (char*)buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    *syscall_completa = malloc(tamanio);
    memcpy(*syscall_completa, (char*)buffer + desplazamiento, tamanio);

    free(buffer);
}

void enviar_notificacion_memoria_disponible(int socket)
{
    t_paquete* paquete = crear_paquete(OP_MEM_DISPONIBLE);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void enviar_write_memory_stick(int socket, uint32_t offset, void* datos, uint32_t tamanio)
{
    t_paquete* paquete = crear_paquete(OP_MEM_WRITE);

    agregar_a_paquete(paquete, &offset, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t));
    agregar_a_paquete(paquete, datos, tamanio);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void recibir_write_memory_stick(int socket, uint32_t* offset, uint32_t* tamanio, void** datos)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if(buffer == NULL) return;
    int desplazamiento = 0;
    int tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(offset, (char*)buffer + desplazamiento, tamanio_campo);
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

void enviar_read_memory_stick(int socket, uint32_t offset, uint32_t tamanio)
{
    t_paquete* paquete = crear_paquete(OP_MEM_READ);

    agregar_a_paquete(paquete, &offset, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio,sizeof(uint32_t));

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void recibir_read_memory_stick(int socket, uint32_t* offset, uint32_t* tamanio)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if(buffer == NULL) return;
    int desplazamiento = 0;
    int tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(offset, (char*)buffer + desplazamiento, tamanio_campo);
    desplazamiento += tamanio_campo;

    memcpy(&tamanio_campo, (char*)buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(tamanio, (char*)buffer + desplazamiento, tamanio_campo);

    free(buffer);
}

void enviar_respuesta_read_memory_stick(int socket, void* datos, uint32_t tamanio)
{
    t_paquete* paquete = crear_paquete(OP_MEM_READ);

    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t));
    agregar_a_paquete(paquete, datos, tamanio);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);
}

void* recibir_respuesta_read_memory_stick(int socket, uint32_t* tamanio)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if(buffer == NULL) return NULL;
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

void comienzo_compactacion(int socket)
{
    t_paquete* paquete = crear_paquete(OP_INIT_COMPACT);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void fin_compactacion(int socket)
{
    t_paquete* paquete = crear_paquete(OP_END_COMPACT);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void pedido_segment_max_size(int socket)
{
    t_paquete* paquete = crear_paquete(OP_SEG_MAX_SIZE);

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void enviar_segment_max_size(int socket, uint32_t seg_max_size)
{
    t_paquete* paquete = crear_paquete(OP_SEG_MAX_SIZE);

    agregar_a_paquete(paquete, &seg_max_size, sizeof(uint32_t));

    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

uint32_t recibir_segment_max_size(int socket)
{
    int size;
    void* buffer = recibir_buffer(&size, socket);

    int desplazamiento = 0;
    int tamanio;

    uint32_t seg_max_size;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&seg_max_size, buffer + desplazamiento, tamanio);

    free(buffer);

    return seg_max_size;
}


void enviar_proceso_a_ejecutar(int socket, uint32_t pid, int quantum) {
    t_paquete* paquete = crear_paquete(OP_ENVIAR_PID);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &quantum, sizeof(int));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void enviar_proceso_fin_quantum(int socket, uint32_t pid, int quantum) {
    t_paquete* paquete = crear_paquete(OP_FIN_QUANTUM);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &quantum, sizeof(int));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

// Envia una interrupcion a la CPU que ejecuta el PID indicado.
// Reusa OP_INTERRUPCION y el mismo formato que recibir_proceso (pid + quantum).
void enviar_interrupcion(int socket, uint32_t pid) {
    t_paquete* paquete = crear_paquete(OP_INTERRUPCION);
    int quantum = 0;
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    agregar_a_paquete(paquete, &quantum, sizeof(int));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}


proceso* recibir_proceso(int socket) {
    int size;
    void* buffer = recibir_buffer(&size, socket);
    if (buffer == NULL) return NULL;

    proceso* proc = malloc(sizeof(proceso));
    int desplazamiento = 0;
    int tamanio_leido;

    memcpy(&tamanio_leido, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(&(proc->pid), buffer + desplazamiento, tamanio_leido);
    desplazamiento += tamanio_leido;

    memcpy(&tamanio_leido, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(&(proc->quantum), buffer + desplazamiento, tamanio_leido);
    desplazamiento += tamanio_leido;

    free(buffer);
    return proc;
}

/* =========================
 * SWAP
 * ========================= */

// SWAP -> Kernel Memory: informa tamaño de bloque y tamaño total al iniciar.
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

// Kernel Memory -> SWAP: escritura de un bloque (nro de bloque + contenido).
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

// Kernel Memory -> SWAP: lectura de un bloque (solo el nro de bloque).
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

// SWAP -> Kernel Memory: respuesta de lectura con los bytes del bloque.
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