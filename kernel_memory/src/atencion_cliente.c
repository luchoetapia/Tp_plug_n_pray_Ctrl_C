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
    case OP_INFO_MEMORY_STICK:
    {
        char *ip = NULL;
        char *puerto = NULL;

        // funcion que deserializa primero ip y despues puerto
        recibir_info_memory_stick(client_df, &ip, &puerto);

        log_info(logger, "M. STICK disponible en IP=%s PUERTO=%s", ip, puerto);

        avisar_cpus_nuevo_memory_stick(ip, puerto);

        free(ip);
        free(puerto);
        break;
    }
    case OP_PEDIR_INSTRUCCION:
    {
        int pid;
        int pc;

        recibir_pedido_instruccion(client_df, &pid, &pc);

        char *instruccion = obtener_instruccion(pid, pc);

        log_info(logger, "Pedido de instruccion: PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);

        enviar_instruccion(client_df, instruccion);

        free(instruccion);

        break;
    }
    case OP_MEM_FREE:
    {
        int espacio_libre = MEMORIA_LIBRE_MOCK;
        enviar_espacio_libre(client_df, espacio_libre);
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

void avisar_cpus_nuevo_memory_stick(char *ip, char *puerto)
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
        enviar_info_memory_stick(socket, ip, puerto);
    }

    list_destroy(sockets_cpu);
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

char *obtener_instruccion(int pid, int pc)
{
    pthread_mutex_lock(&mutex_programas);
    t_programa *programa = buscar_programa(pid);
    pthread_mutex_unlock(&mutex_programas);

    if (programa == NULL)
        return strdup("ERROR");

    if (pc >= list_size(programa->instrucciones))
        return strdup("FIN");

    char *instruccion = list_get(programa->instrucciones, pc);

    return strdup(instruccion);
}

t_programa *buscar_programa(int pid)
{
    bool _mismo_pid(void *elem)
    {
        return ((t_programa *)elem)->pid == pid;
    }

    return list_find(programas, _mismo_pid);
}