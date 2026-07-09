#include <memory_sticks.h>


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
    stick->ip = strdup(ip);
    stick->puerto = strdup(puerto);

    pthread_mutex_lock(&mutex_m_sticks);

    uint32_t inicio = tope_global_m_sticks;
    tope_global_m_sticks += tamanio;

    stick->inicio_global = inicio;

    crear_hueco(inicio, tamanio);

    log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio);
    log_info(logger, "Guardando memory stick de tamaño %d, con inicio en %d", tamanio, inicio);

    list_add(memory_sticks, stick);
    pthread_mutex_unlock(&mutex_m_sticks);
}

// Le envia a una CPU recien conectada todos los Memory Sticks YA registrados.
// Sin esto, una CPU que se conecta despues de que el stick ya estaba conectado
// nunca se entera de su existencia (avisar_cpus_nuevo_memory_stick solo notifica
// a las CPUs presentes al momento en que el stick se conecta) -> su lista queda
// vacia y toda lectura/escritura falla con "fallo escritura/lectura".
void avisar_sticks_existentes_a_cpu(int socket_cpu)
{
    pthread_mutex_lock(&mutex_m_sticks);
    for (int i = 0; i < list_size(memory_sticks); i++)
    {
        t_memory_stick* stick = list_get(memory_sticks, i);
        enviar_info_memory_stick(socket_cpu, stick->ip, stick->puerto, stick->tamanio);
    }
    pthread_mutex_unlock(&mutex_m_sticks);
}

void notificar_kernel_scheduler_mem_disp()
{
    t_cliente* cliente = buscar_cliente_por_modulo(MODULO_KERNEL_SCHEDULER);

    enviar_notificacion_memoria_disponible(cliente->socket);
}

// Si se cae un Memory Stick, la memoria de usuario queda corrupta: no se puede
// seguir sirviendo lecturas/escrituras. Se avisa al Scheduler para que dispare el BSOD.
void notificar_kernel_scheduler_mem_corrupta()
{
    t_cliente* cliente = buscar_cliente_por_modulo(MODULO_KERNEL_SCHEDULER);

    if (cliente == NULL)
    {
        log_error(logger, "Memoria corrupta pero el Kernel Scheduler no esta conectado");
        return;
    }

    enviar_notificacion_memoria_corrupta(cliente->socket);
}

t_memory_stick* buscar_memory_stick(uint32_t direccion_fisica)
{
    pthread_mutex_lock(&mutex_m_sticks);

    t_memory_stick* encontrado = NULL;

    for(int i = 0; i < list_size(memory_sticks); i++)
    {
        t_memory_stick* stick = list_get(memory_sticks, i);

        uint32_t inicio = stick->inicio_global;
        uint32_t fin = inicio + stick->tamanio - 1;

        if(direccion_fisica >= inicio &&
           direccion_fisica <= fin)
        {
            encontrado = stick;
            break;
        }
    }

    pthread_mutex_unlock(&mutex_m_sticks);

    return encontrado;
}

uint32_t obtener_offset_stick(t_memory_stick* stick, uint32_t direccion_fisica)
{
    return direccion_fisica - stick->inicio_global;
}

uint32_t bytes_hasta_fin_stick(t_memory_stick* stick, uint32_t direccion_fisica)
{
    uint32_t offset = direccion_fisica - stick->inicio_global;

    return stick->tamanio - offset;
}

t_memory_stick* buscar_siguiente_stick(t_memory_stick* stick_actual)
{
    pthread_mutex_lock(&mutex_m_sticks);

    t_memory_stick* siguiente = NULL;

    for(int i = 0; i < list_size(memory_sticks); i++)
    {
        t_memory_stick* stick = list_get(memory_sticks, i);

        if(stick == stick_actual)
        {
            if(i + 1 < list_size(memory_sticks))
            {
                siguiente = list_get(memory_sticks, i + 1);
            }

            break;
        }
    }

    pthread_mutex_unlock(&mutex_m_sticks);

    return siguiente;
}