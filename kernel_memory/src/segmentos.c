#include <segmentos.h>

void crear_hueco(uint32_t inicio, uint32_t tamanio)
{
    t_hueco* hueco = malloc(sizeof(t_hueco));

    hueco->base = inicio;
    hueco->tamanio = tamanio;

    pthread_mutex_lock(&mutex_huecos);

    list_add(huecos, hueco);

    consolidar_huecos();

    pthread_mutex_unlock(&mutex_huecos);
}

void eliminar_hueco(t_hueco *hueco)
{
    pthread_mutex_lock(&mutex_huecos);
    list_remove_element(huecos, hueco);
    pthread_mutex_unlock(&mutex_huecos);

    free(hueco);
}

void consolidar_huecos()
{
    ordenar_huecos_por_base();

    int i = 0;

    while(i < list_size(huecos) - 1)
    {
        t_hueco* actual = list_get(huecos, i);
        t_hueco* siguiente = list_get(huecos, i + 1);

        if(actual->base + actual->tamanio == siguiente->base)
        {
            actual->tamanio += siguiente->tamanio;

            list_remove(huecos, i + 1);
            free(siguiente);
        }
        else
        {
            i++;
        }
    }
}

void ordenar_huecos_por_base()
{
    bool ordenar_por_base(void* a, void* b)
    {
        return ((t_hueco*)a)->base < ((t_hueco*)b)->base;
    }

    list_sort(huecos, ordenar_por_base);
}

bool hay_hueco_suficiente(uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_huecos);
    
    for(int i=0; i < list_size(huecos); i++)
    {
        t_hueco* hueco = list_get(huecos, i);
        if (hueco->tamanio >= tamanio)
        {
            pthread_mutex_unlock(&mutex_huecos);
            return true;
        }
    }

    pthread_mutex_unlock(&mutex_huecos);

    return false;
}

t_hueco* buscar_hueco_best_fit(uint32_t tamanio)
{
    // precondicion: mutex_huecos debe estar tomado

    t_hueco *hueco_best_fit = NULL;

    for(int i = 0; i < list_size(huecos); i++)
    {
        t_hueco *hueco = list_get(huecos, i);

        bool tamanio_suficiente = hueco->tamanio >= tamanio;
        if((hueco_best_fit == NULL || hueco->tamanio < hueco_best_fit->tamanio) && tamanio_suficiente) hueco_best_fit = hueco;
    }

    return hueco_best_fit;
}

t_hueco* buscar_hueco_worst_fit(uint32_t tamanio)
{
    // precondicion: mutex_huecos debe estar tomado

    t_hueco *hueco_worst_fit = NULL;

    for(int i = 0; i < list_size(huecos); i++)
    {
        t_hueco *hueco = list_get(huecos, i);

        bool tamanio_suficiente = hueco->tamanio >= tamanio;
        if((hueco_worst_fit == NULL || hueco->tamanio > hueco_worst_fit->tamanio) && tamanio_suficiente) hueco_worst_fit = hueco;
    }

    return hueco_worst_fit;
}

bool crear_segmento(uint32_t pid, uint32_t id_segmento, uint32_t tamanio)
{
    t_contexto_ejecucion* contexto = buscar_contexto(pid);
    if(contexto == NULL) return false;

    // Un segmento no puede superar segment_max_size: la traducción de direcciones
    // asume id = dir_logica / segment_max_size, así que un segmento mayor rompería
    // el direccionamiento de los segmentos siguientes.
    uint32_t tam_max_segmento = (uint32_t)strtoul(config_kmemory->segment_max_size, NULL, 10);
    if(tamanio == 0 || tamanio > tam_max_segmento)
    {
        log_warning(logger, "PID %d - Segmento %d - Tamaño inválido: %d (máx %d)", pid, id_segmento, tamanio, tam_max_segmento);
        return false;
    }

    // Evitar id_segmento duplicado para el mismo PID (dejaría entradas fantasma
    // en la tabla y traducir_direccion resolvería siempre la primera).
    bool _id_ya_existe(void* elem) { return ((t_segmento*)elem)->id_segmento == id_segmento; }

    pthread_mutex_lock(&mutex_tabla_segmentos);
    bool duplicado = list_find(contexto->tabla_segmentos, _id_ya_existe) != NULL;
    pthread_mutex_unlock(&mutex_tabla_segmentos);

    if(duplicado)
    {
        log_warning(logger, "PID %d - Segmento %d ya existe", pid, id_segmento);
        return false;
    }

    pthread_mutex_lock(&mutex_memoria);
    pthread_mutex_lock(&mutex_huecos);

    t_hueco *hueco;

    if(strcmp(config_kmemory->allocation_strategy, "BEST") == 0) hueco = buscar_hueco_best_fit(tamanio);
    else if (strcmp(config_kmemory->allocation_strategy, "WORST") == 0) hueco = buscar_hueco_worst_fit(tamanio);
    else 
    {
        log_error(logger, "Estrategia de asignación no reconocida: %s", config_kmemory->allocation_strategy);
        pthread_mutex_unlock(&mutex_memoria);
        pthread_mutex_unlock(&mutex_huecos);
        return false;
    }
    
    if(hueco == NULL)
    {
        log_warning(logger, "No se pudo encontrar un hueco de tamaño: %d", tamanio);
        pthread_mutex_unlock(&mutex_memoria);
        pthread_mutex_unlock(&mutex_huecos);
        return false;
    }

    t_segmento_memoria *segmento = malloc(sizeof(t_segmento_memoria));
    segmento->pid = pid;
    segmento->id_segmento = id_segmento;
    segmento->tamanio = tamanio;
    segmento->base = hueco->base;


    uint32_t base_nueva = hueco->base + tamanio;
    uint32_t tam_nuevo = hueco->tamanio - tamanio;
    list_remove_element(huecos, hueco);
    free(hueco);
    if(tam_nuevo > 0)
    {
        t_hueco* nuevo_hueco = malloc(sizeof(t_hueco));
        nuevo_hueco->base = base_nueva;
        nuevo_hueco->tamanio = tam_nuevo;

        list_add(huecos, nuevo_hueco);

        consolidar_huecos();
    }
    pthread_mutex_unlock(&mutex_huecos);

    t_segmento *segmento_tabla = malloc(sizeof(t_segmento));
    segmento_tabla->id_segmento = id_segmento;
    segmento_tabla->base = segmento->base;
    segmento_tabla->limite = tamanio;

    pthread_mutex_lock(&mutex_segmentos);
    list_add(segmentos_memoria, segmento);
    pthread_mutex_unlock(&mutex_segmentos);

    pthread_mutex_lock(&mutex_tabla_segmentos);
    list_add(contexto->tabla_segmentos, segmento_tabla);
    pthread_mutex_unlock(&mutex_tabla_segmentos);

    log_info(logger, "## PID: %d - Segmento Creado %d - Tamaño: %d", pid, id_segmento, tamanio);

    pthread_mutex_unlock(&mutex_memoria);
    return true;
}

bool eliminar_segmento(uint32_t pid, uint32_t id_segmento)
{
    pthread_mutex_lock(&mutex_memoria);
    pthread_mutex_lock(&mutex_segmentos);

    bool _mismo_segmento(void* elem)
    {
        t_segmento_memoria* segmento = elem;

        return segmento->pid == pid && segmento->id_segmento == id_segmento;
    }

    t_segmento_memoria* segmento = list_remove_by_condition(segmentos_memoria, _mismo_segmento);

    pthread_mutex_unlock(&mutex_segmentos);

    if(segmento == NULL)
    {
        log_warning(logger, "Segmento con id %d no encontrado", id_segmento);
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    crear_hueco(segmento->base, segmento->tamanio);

    t_contexto_ejecucion* contexto = buscar_contexto(pid);
    if(contexto == NULL)
    {
        log_warning(logger, "No se encontró el contexto al intentar eliminar el segmento con id %d", id_segmento);
        pthread_mutex_unlock(&mutex_memoria);
        free(segmento);
        return false;
    }

    pthread_mutex_lock(&mutex_tabla_segmentos);

    bool _mismo_segmento_tabla(void* elem)
    {
        t_segmento* seg = elem;

        return seg->id_segmento == id_segmento;
    }

    t_segmento* segmento_tabla = list_remove_by_condition(contexto->tabla_segmentos, _mismo_segmento_tabla);

    pthread_mutex_unlock(&mutex_tabla_segmentos);
    
    if(segmento_tabla == NULL)
    {
        log_warning(logger, "Segmento con id %d no encontrado en tabla de segmentos", id_segmento);
        pthread_mutex_unlock(&mutex_memoria);
        free(segmento);
        return false;
    }

    free(segmento);
    free(segmento_tabla);

    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## PID: %d - Segmento Eliminado %d", pid, id_segmento);

    return true;
}

bool traducir_direccion(uint32_t pid, uint32_t direccion_logica, uint32_t tamanio, uint32_t* direccion_fisica)
{
    uint32_t tam_max_segmento = (uint32_t)strtoul(config_kmemory->segment_max_size, NULL, 10);
    uint32_t id_segmento = direccion_logica / tam_max_segmento;
    uint32_t desplazamiento = direccion_logica % tam_max_segmento;

    t_contexto_ejecucion* contexto = buscar_contexto(pid);

    if(contexto == NULL)
    {
        log_warning(logger, "PID %d sin contexto", pid);
        return false;
    }

    bool _mismo_segmento(void* elem)
    {
        t_segmento* seg = elem;
        return seg->id_segmento == id_segmento;
    }

    pthread_mutex_lock(&mutex_tabla_segmentos);

    t_segmento* segmento = list_find(contexto->tabla_segmentos, _mismo_segmento);

    pthread_mutex_unlock(&mutex_tabla_segmentos);

    if(segmento == NULL)
    {
        log_warning(logger, "PID %d - Segmento %d inexistente", pid, id_segmento);
        return false;
    }

    if(desplazamiento + tamanio > segmento->limite)
    {
        log_warning(logger, "PID %d - SEG_FAULT - Segmento %d", pid, id_segmento);
        return false;
    }

    *direccion_fisica = segmento->base + desplazamiento;

    return true;
}

bool compactar_memoria()
{
    pthread_mutex_lock(&mutex_memoria);

    log_info(logger, "Comenzando compactación");
    t_cliente* kernel_s = buscar_cliente_por_modulo(MODULO_KERNEL_SCHEDULER);
    comienzo_compactacion(kernel_s->socket);

    if(!recibir_ok(kernel_s->socket))
        {
            log_error(logger, "Error avisando compactación a Kernel Scheduler");
            pthread_mutex_unlock(&mutex_memoria);
            return false;
        }

    pthread_mutex_lock(&mutex_segmentos);

    ordenar_segmentos_por_base();

    uint32_t proxima_base_libre = 0;

    for(int i = 0; i < list_size(segmentos_memoria); i++)
    {
        t_segmento_memoria* segmento = list_get(segmentos_memoria, i);

        if(segmento->base != proxima_base_libre)
        {
            if(!mover_segmento(segmento, proxima_base_libre))
            {
                pthread_mutex_unlock(&mutex_segmentos);
                pthread_mutex_unlock(&mutex_memoria);
                return false;
            }

            segmento->base = proxima_base_libre;

            if(!actualizar_base_segmento(segmento))
            {
                pthread_mutex_unlock(&mutex_segmentos);
                pthread_mutex_unlock(&mutex_memoria);
                return false;
            }
        }

        proxima_base_libre += segmento->tamanio;
    }

    pthread_mutex_unlock(&mutex_segmentos);

    pthread_mutex_lock(&mutex_huecos);

    list_clean_and_destroy_elements(huecos, free);

    t_hueco* hueco = malloc(sizeof(t_hueco));

    uint32_t memoria_tot = memoria_total();

    hueco->base = proxima_base_libre;
    hueco->tamanio = memoria_tot - proxima_base_libre;

    list_add(huecos, hueco);

    pthread_mutex_unlock(&mutex_huecos);

    int delay_ms = atoi(config_kmemory->compaction_delay);
    usleep(delay_ms * 1000);

    fin_compactacion(kernel_s->socket);
    log_info(logger, "Compactación exitosa");

    pthread_mutex_unlock(&mutex_memoria);

    return true;
}

void ordenar_segmentos_por_base()
{
    bool ordenar_por_base(void* a, void* b)
    {
        return ((t_segmento_memoria*)a)->base < ((t_segmento_memoria*)b)->base;
    }

    list_sort(segmentos_memoria, ordenar_por_base);
}

bool mover_segmento(t_segmento_memoria* segmento, uint32_t nueva_base)
{
    void* destino = malloc(segmento->tamanio);

    if(destino == NULL) return false;

    if(!leer_memoria_fisica(segmento->base, destino, segmento->tamanio))
    {
        free(destino);
        return false;
    }

    if(!escribir_memoria_fisica(nueva_base, destino, segmento->tamanio))
    {
        free(destino);
        return false;
    }

    free(destino);

    return true;
}

bool actualizar_base_segmento(t_segmento_memoria* segmento)
{
    t_contexto_ejecucion* contexto = buscar_contexto(segmento->pid);

    if(contexto == NULL) return false;

    bool mismo_segmento(void* elem)
    {
        t_segmento* seg = elem;

        return seg->id_segmento == segmento->id_segmento;
    }

    pthread_mutex_lock(&mutex_tabla_segmentos);

    t_segmento* seg = list_find(contexto->tabla_segmentos, mismo_segmento);

    if(seg != NULL) seg->base = segmento->base;

    pthread_mutex_unlock(&mutex_tabla_segmentos);

    return true;
}