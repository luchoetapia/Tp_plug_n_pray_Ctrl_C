#include <atencion_cliente.h>


void *atender_cliente(void *arg)
{
    int client_df = *(int *)arg;
    free(arg);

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

    while (1)
    {
        int op = recibir_operacion(client_df);
        
        if (op <= 0)
        {
            log_info(logger, "Cliente desconectado: %d", client_df);
            break;
        }

        log_info(logger, "Operacion recibida: %d", op);

        switch (op)
        {
        case OP_MENSAJE:
            char *msg = recibir_string(client_df);
            log_info(logger, "Mensaje recibido: %s", msg);
            free(msg);
            break;

        case OP_INFO_MEMORY_STICK:
        
            char *ip = NULL;
            char *puerto = NULL;

            //funcion que deserializa primero ip y despues puerto
            recibir_info_memory_stick(client_df, &ip, &puerto);

            log_info(logger, "M. STICK disponible en IP=%s PUERTO=%s", ip, puerto);

            avisar_cpus_nuevo_memory_stick(ip, puerto);

            free(ip);
            free(puerto);
            break;
        

        default:
            log_warning(logger, "Operacion desconocida");
            break;
        }
    }

    pthread_mutex_lock(&mutex_clientes);

    // buscar y eliminar el cliente de la lista
    bool _mismo_cliente(void *elem)
    {
        return ((t_cliente *)elem)->socket == client_df;
    }

    t_cliente *cliente_removido = list_remove_by_condition(clientes_conectados, _mismo_cliente);

    pthread_mutex_unlock(&mutex_clientes);

    // liberar memoria
    if (cliente_removido != NULL)
    {
        free(cliente_removido);
    }

    close(client_df);
    return NULL;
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

void avisar_cpus_nuevo_memory_stick(char* ip, char* puerto) {
    pthread_mutex_lock(&mutex_clientes);

    for (int i = 0; i < list_size(clientes_conectados); i++) {
        t_cliente* cliente = list_get(clientes_conectados, i);

        if (cliente->modulo == MODULO_CPU) {
            enviar_info_memory_stick(cliente->socket, ip, puerto);
        }
    }

    pthread_mutex_unlock(&mutex_clientes);
}