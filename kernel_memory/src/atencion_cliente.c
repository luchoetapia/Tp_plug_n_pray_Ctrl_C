#include <atencion_cliente.h>

void *atender_cliente(void *arg)
{
    int client_df = *(int *)arg;
    free(arg);

    t_cliente *cliente = identificar_cliente(client_df);

    if (cliente == NULL)
        return NULL;

    while (1)
    {
        int op = recibir_operacion(client_df);

        if (op <= 0)
        {
            log_info(logger, "Cliente desconectado: %d", client_df);
            break;
        }

        log_info(logger, "Operacion recibida: %d", op);

        procesar_operacion(client_df, op);
    }

    eliminar_cliente(client_df);

    close(client_df);
    return NULL;
}

void procesar_operacion(int client_df, int op)
{
    switch (op)
    {
    case OP_MENSAJE:
    {
        char *msg = recibir_string(client_df);
        log_info(logger, "Mensaje recibido: %s", msg);
        free(msg);
        break;
    }
    case OP_NUEVO_MEMORY_STICK:
    {
        char *ip = NULL;
        char *puerto = NULL;
        uint32_t tamanio;

        // funcion que deserializa primero ip y despues puerto
        recibir_info_memory_stick(client_df, &ip, &puerto, &tamanio);

        log_info(logger, "M. STICK disponible en IP=%s PUERTO=%s", ip, puerto);

        guardar_memory_stick(ip, puerto, tamanio);

        avisar_cpus_nuevo_memory_stick(ip, puerto, tamanio);

        notificar_kernel_scheduler_mem_disp();

        free(ip);
        free(puerto);
        break;
    }
    case OP_PEDIR_INSTRUCCION:
    {
        uint32_t pid;
        int pc;

        recibir_pedido_instruccion(client_df, &pid, &pc);

        char *instruccion = obtener_instruccion(pid, pc);

        log_info(logger, "Pedido de instruccion: PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);

        enviar_instruccion(client_df, instruccion);

        free(instruccion);

        break;
    }
    case OP_MEM_WRITE:
    {
        // por ahora no hay lógica
        recibir_buffer_dummy(client_df);

        enviar_ok(client_df);
        break;
    }
    case OP_MEM_READ:
    {
        recibir_buffer_dummy(client_df);

        enviar_mensaje(client_df, "DUMMY_DATA");
        break;
    }
    case OP_CREAR_PROCESO:
    {
        uint32_t pid;
        char *path;
        log_info(logger, "Solicitud de creación de proceso recibida");

        recibir_crear_proceso(client_df, &pid, &path);

        char path_completo[4096]; // valor arbitrario para no quedarme corto con el path
        sprintf(path_completo, "%s/%s", scripts_basepath, path);

        t_programa *programa = cargar_programa(pid, path_completo);

        log_info(logger, "Creando proceso: PID: %d - Path: %s - Tamaño estimado: %d", pid, path_completo, programa ? programa->tamanio_estimado : -1);

        if (programa == NULL)
        {
            log_error(logger, "No se pudo cargar el programa");
            enviar_respuesta_memoria(client_df, false);
            free(path);
            break;
        }

        if (!hay_memoria_suficiente(programa->tamanio_estimado))
        {
            log_info(logger, "No hay memoria suficiente para el proceso %d. Rechazando creación.", pid);
            enviar_respuesta_memoria(client_df, false);
            destruir_programa(programa);
            free(path);
            break;
        }

        reservar_memoria(programa->tamanio_estimado);

        guardar_programa(programa);

        t_contexto_ejecucion *contexto = crear_contexto_inicial(pid);
        guardar_contexto(contexto);

        log_info(logger, "Proceso %d cargado en memoria. Enviando respuesta positiva.", pid);
        enviar_respuesta_memoria(client_df, true);

        free(path);

        break;
    }
    case OP_MEM_CHECK:
    {
        uint32_t pid;
        recibir_check_memoria(client_df, &pid);

        t_programa *prog = buscar_programa(pid);

        if (!prog)
        {
            enviar_respuesta_memoria(client_df, false);
            break;
        }

        bool ok = hay_memoria_suficiente(prog->tamanio_estimado);

        enviar_respuesta_memoria(client_df, ok);

        break;
    }
    case OP_CONTEXTO_EJECUCION:
    {
        uint32_t pid;
        pid = recibir_pedido_contexto(client_df);

        t_contexto_ejecucion *contexto = buscar_contexto(pid);

        if (contexto == NULL)
        {
            log_warning(logger, "Contexto de pid %d no encontrado", pid);
            enviar_error(client_df);
            break;
        }

        enviar_contexto(client_df, contexto);

        log_info(logger, "Enviado contexto de ejecución del proceso con pid: %d", pid);

        break;
    }
    case OP_ACTUALIZAR_CONTEXTO:
    {
        t_contexto_ejecucion *contexto;
        contexto = recibir_contexto(client_df);

        actualizar_contexto(contexto);

        free(contexto);
        break;
    }
    default:
        log_warning(logger, "Operacion desconocida");
        break;
    }
}

t_cliente *buscar_cliente_por_modulo(t_modulo modulo)
{
    bool _es_del_modulo(void *elem)
    {
        return ((t_cliente *)elem)->modulo == modulo;
    }

    pthread_mutex_lock(&mutex_clientes);
    t_cliente *encontrado = list_find(clientes_conectados, _es_del_modulo);
    pthread_mutex_unlock(&mutex_clientes);

    return encontrado;
}

void avisar_cpus_nuevo_memory_stick(char *ip, char *puerto, uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_clientes);

    // copio los sockets primero
    t_list *sockets_cpu = list_create();

    for (int i = 0; i < list_size(clientes_conectados); i++)
    {
        t_cliente *cliente = list_get(clientes_conectados, i);

        if (cliente->modulo == MODULO_CPU)
        {
            list_add(sockets_cpu, (void *)(long)cliente->socket);
        }
    }

    pthread_mutex_unlock(&mutex_clientes);

    // luego envío fuera del lock
    for (int i = 0; i < list_size(sockets_cpu); i++)
    {
        int socket = (int)(long)list_get(sockets_cpu, i);
        enviar_info_memory_stick(socket, ip, puerto, tamanio);
    }

    list_destroy(sockets_cpu);
}

void guardar_memory_stick(char* ip, char* puerto, uint32_t tamanio)
{
    t_memory_stick* stick = malloc(sizeof(t_memory_stick));
    stick->socket = crear_conexion(ip, puerto);
    stick->tamanio = tamanio;

    pthread_mutex_lock(&mutex_memoria);
    uint32_t inicio = memoria_total;
    memoria_total += tamanio;
    pthread_mutex_unlock(&mutex_memoria);

    pthread_mutex_lock(&mutex_m_sticks);
    list_add(memory_sticks, stick);
    pthread_mutex_unlock(&mutex_m_sticks);
}

void notificar_kernel_scheduler_mem_disp()
{
    pthread_mutex_lock(&mutex_clientes);
    for (int i = 0; i < list_size(clientes_conectados); i++)
    {
        t_cliente *cliente = list_get(clientes_conectados, i);

        if (cliente->modulo == MODULO_KERNEL_SCHEDULER)
        {
            enviar_notificacion_mas_memoria_disponible(cliente->socket);
        }
    }
    pthread_mutex_unlock(&mutex_clientes);
}

t_cliente *identificar_cliente(int client_df)
{
    int op = recibir_operacion(client_df);

    if (op != OP_IDENTIFICACION_MODULO)
    {
        close(client_df);
        return NULL;
    }

    t_modulo modulo = recibir_modulo(client_df);

    t_cliente *cliente = malloc(sizeof(t_cliente));
    cliente->socket = client_df;
    cliente->modulo = modulo;

    pthread_mutex_lock(&mutex_clientes);
    list_add(clientes_conectados, cliente);
    pthread_mutex_unlock(&mutex_clientes);

    log_info(logger, "Cliente conectado: socket=%d modulo=%d", client_df, modulo);

    return cliente;
}

void eliminar_cliente(int client_df)
{
    pthread_mutex_lock(&mutex_clientes);

    bool _mismo_cliente(void *elem)
    {
        return ((t_cliente *)elem)->socket == client_df;
    }

    t_cliente *cliente_removido = list_remove_by_condition(clientes_conectados, _mismo_cliente);

    pthread_mutex_unlock(&mutex_clientes);

    if (cliente_removido != NULL)
    {
        log_info(logger, "Cliente eliminado: socket=%d", client_df);
        free(cliente_removido);
    }
}