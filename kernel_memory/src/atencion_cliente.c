#include <atencion_cliente.h>

void *atender_cliente(void *arg)
{
    int client_df = *(int *)arg;
    free(arg);

    t_cliente *cliente = identificar_cliente(client_df);

    if (cliente == NULL)
        return NULL;

    if (cliente->modulo == MODULO_SWAP) {
        atender_conexion_swap(client_df);
        return NULL;
    }

    // Una CPU que se conecta debe conocer los Memory Sticks ya registrados.
    if (cliente->modulo == MODULO_CPU) {
        avisar_sticks_existentes_a_cpu(client_df);
    }

    while (1)
    {
        int op = recibir_operacion(client_df);

        if (op <= 0)
        {
            log_info(logger, "Cliente desconectado: %d", client_df);

            // La caida de un Memory Stick deja la memoria de usuario corrupta:
            // hay que avisarle al Scheduler para que finalice todo (BSOD).
            if (cliente->modulo == MODULO_MEMORY_STICK)
            {
                log_error(logger, "Se desconecto un Memory Stick: memoria corrupta");
                notificar_kernel_scheduler_mem_corrupta();
            }

            break;
        }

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

        log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);

        int delay_ms = atoi(config_kmemory->instruction_delay);
        usleep(delay_ms * 1000);

        enviar_instruccion(client_df, pid, pc, instruccion);

        free(instruccion);

        break;
    }
    case OP_IO_STDIN:
    {
        uint32_t pid, direccion_logica;
        char* datos = NULL;
        int tamanio;

        recibir_stdin(client_df, &pid, &tamanio, &direccion_logica, &datos);

        log_info(logger, "Escribiendo en la dirección logica %d del pid %d", direccion_logica, pid);
        if(!escribir_memoria(pid, direccion_logica, datos, (uint32_t) tamanio))
        {
            log_error(logger, "Hubo un error en la escritura de la dirección logica %d del pid %d", direccion_logica, pid);
        }
        else
        {
            uint32_t direccion_fisica;
            traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica);
            log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, tamanio);
        }

        // Ack SIEMPRE: el Kernel espera esta respuesta para recien despues pasar
        // el proceso a READY (garantiza que el input ya esta en memoria).
        t_paquete* ack_stdin = crear_paquete(OP_IO_STDIN);
        enviar_paquete(ack_stdin, client_df);
        eliminar_paquete(ack_stdin);

        free(datos);
        break;
    }
    case OP_IO_STDOUT:
    {
        uint32_t pid, direccion_logica;
        int tamanio;

        recibir_stdout(client_df, &pid, &tamanio, &direccion_logica);

        char* destino = malloc(tamanio + 1); // +1 para null-terminar antes de enviar
        if (destino == NULL)
        {
            log_error(logger, "Error al reservar memoria para char* destino en petición de lectura");
            break;
        }

        log_info(logger, "Leyendo en la dirección logica %d del pid %d", direccion_logica, pid);
        if(!leer_memoria(pid, direccion_logica, destino, (uint32_t) tamanio))
        {
            log_error(logger, "Hubo un error en la lectura de la dirección logica %d del pid %d", direccion_logica, pid);
            free(destino);
            break;
        }
        destino[tamanio] = '\0';

        uint32_t direccion_fisica;
        traducir_direccion(pid, direccion_logica, tamanio, &direccion_fisica);
        log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, tamanio);

        // Devolver los bytes leidos al Kernel Scheduler (intermediario hacia la IO STDOUT).
        enviar_stdout_a_scheduler(client_df, destino, tamanio + 1);

        free(destino);
        break;
    }
    case OP_MEM_ALLOC:
    {
        uint32_t pid, id_segmento;
        int tamanio;

        recibir_mem_alloc(client_df, &pid, &id_segmento, &tamanio);

        log_info(logger, "Creando segmento con id %d del pid %d", id_segmento, pid);
        bool exito_alloc = asignar_segmento(pid, id_segmento, (uint32_t) tamanio);
        if(!exito_alloc)
            log_info(logger, "Error en la creacion del segmento con id %d del pid %d", id_segmento, pid);

        // Se informa el resultado: si fallo por falta de espacio el Kernel deja al
        // Proceso esperando memoria en vez de continuarlo con un segmento inexistente.
        enviar_respuesta_mem_alloc(client_df, exito_alloc);

        break;
    }
    case OP_MEM_FREE:
    {
        uint32_t pid, id_segmento;

        recibir_mem_free(client_df, &pid, &id_segmento);

        log_info(logger, "Eliminando segmento con id %d del pid %d", id_segmento, pid);
        if(!eliminar_segmento(pid, id_segmento))
            log_info(logger, "Error en la eliminación del segmento con id %d del pid %d", id_segmento, pid);
        //log de exito en función de eliminar_segmento()

        // Responder SIEMPRE para desbloquear al Kernel (sem_mem_free) y re-despachar al CPU.
        t_paquete* respuesta_free = crear_paquete(OP_MEM_FREE);
        enviar_paquete(respuesta_free, client_df);
        eliminar_paquete(respuesta_free);

        break;
    }
    case OP_CREAR_PROCESO:
    {
        uint32_t pid;
        char *path;
        log_info(logger, "Solicitud de creación de proceso recibida");

        recibir_crear_proceso(client_df, &pid, &path);

        char path_completo[4096]; // valor arbitrario para no quedarme corto con el path
        sprintf(path_completo, "%s/%s", config_kmemory->scripts_basepath, path);

        t_programa *programa = cargar_programa(pid, path_completo);

        log_info(logger, "Creando proceso: PID: %d - Path: %s - Tamaño estimado: %d", pid, path_completo, programa ? programa->tamanio_estimado : -1);

        if (programa == NULL)
        {
            log_error(logger, "No se pudo cargar el programa");
            enviar_respuesta_memoria(client_df, false);
            free(path);
            break;
        }

        // Los Procesos inician SIN memoria asignada: el pasaje NEW->READY no tiene
        // limitación de memoria (la memoria de usuario solo se consume con MEM_ALLOC).
        // No se estima ni se chequea espacio acá; la creación siempre prospera.
        guardar_programa(programa);

        t_contexto_ejecucion *contexto = crear_contexto_inicial(pid);
        guardar_contexto(contexto);

        log_info(logger, "## PID: %d - Proceso Creado", pid);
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

        bool ok = hay_memoria_suficiente((uint32_t) prog->tamanio_estimado);

        enviar_respuesta_memoria(client_df, ok);

        break;
    }
    case OP_SUSPENDER_PROCESO:
    {
        uint32_t pid;
        recibir_check_memoria(client_df, &pid);

        log_info(logger, "Suspendiendo proceso %d", pid);
        suspender_proceso(pid);
        break;
    }
    case OP_DESSUSPENDER_PROCESO:
    {
        uint32_t pid;
        recibir_check_memoria(client_df, &pid);

        log_info(logger, "Des-suspendiendo proceso %d", pid);
        bool ok = dessuspender_proceso(pid);
        enviar_respuesta_dessuspension(client_df, ok);
        break;
    }
    case OP_FINALIZAR_PROCESO:
    {
        uint32_t pid;
        recibir_check_memoria(client_df, &pid);

        log_info(logger, "Finalizando proceso %d", pid);
        finalizar_proceso_memoria(pid);
        break;
    }
    case OP_SEG_MAX_SIZE:
    {
        // El pedido viaja como paquete con size=0; hay que consumir ese campo
        // para no desincronizar el stream (si no, el 0 se lee como proximo opcode)
        recibir_buffer_dummy(client_df);
        uint32_t tam_max_segmento = (uint32_t)strtoul(config_kmemory->segment_max_size, NULL, 10);
        log_info(logger, "Enviando tam_max_segmento %d", tam_max_segmento);
        enviar_segment_max_size(client_df, tam_max_segmento);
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

        //free(contexto);
        break;
    }
    default:
        log_warning(logger, "Operacion desconocida");
        break;
    }
}

t_cliente *identificar_cliente(int client_df)
{
    int op = recibir_operacion(client_df);

    if (op != OP_IDENTIFICACION_MODULO)
    {
        close(client_df);
        return NULL;
    }

    char *id_cpu = NULL;
    t_modulo modulo = recibir_identificacion_cpu(client_df, &id_cpu);

    t_cliente *cliente = malloc(sizeof(t_cliente));
    cliente->socket = client_df;
    cliente->modulo = modulo;

    pthread_mutex_lock(&mutex_clientes);
    list_add(clientes_conectados, cliente);
    pthread_mutex_unlock(&mutex_clientes);

    log_info(logger, "Cliente conectado: socket=%d modulo=%d", client_df, modulo);

    if (modulo == MODULO_KERNEL_SCHEDULER)
        log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", client_df);
    else if (modulo == MODULO_CPU)
        log_info(logger, "## CPU %s Conectada", id_cpu != NULL ? id_cpu : "?");

    free(id_cpu);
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