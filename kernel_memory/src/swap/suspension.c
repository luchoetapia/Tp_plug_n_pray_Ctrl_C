#include "suspension.h"
#include <programas.h>

// Segmentos que actualmente viven en SWAP (de Procesos suspendidos).
t_list* segmentos_swap = NULL;
pthread_mutex_t mutex_segmentos_swap = PTHREAD_MUTEX_INITIALIZER;

// Administracion de bloques libres del SWAP (cola de numeros de bloque libres).
static t_list* bloques_libres = NULL;
static pthread_mutex_t mutex_bloques_libres = PTHREAD_MUTEX_INITIALIZER;

void inicializar_admin_swap(void) {
    segmentos_swap = list_create();
}

// Inicializa de forma lazy la lista de bloques libres una vez que el SWAP
// informo su tamaño total y su tamaño de bloque al conectarse.
static void asegurar_bloques_libres(void) {
    if (bloques_libres != NULL) return;

    bloques_libres = list_create();
    uint32_t cantidad = cantidad_bloques_swap();

    for (uint32_t i = 0; i < cantidad; i++) {
        uint32_t* nro = malloc(sizeof(uint32_t));
        *nro = i;
        list_add(bloques_libres, nro);
    }
}

static bool tomar_bloque_libre(uint32_t* nro_out) {
    pthread_mutex_lock(&mutex_bloques_libres);
    asegurar_bloques_libres();

    if (list_is_empty(bloques_libres)) {
        pthread_mutex_unlock(&mutex_bloques_libres);
        return false;
    }

    uint32_t* nro = list_remove(bloques_libres, 0);
    *nro_out = *nro;
    free(nro);

    pthread_mutex_unlock(&mutex_bloques_libres);
    return true;
}

static void liberar_bloque(uint32_t nro_bloque) {
    pthread_mutex_lock(&mutex_bloques_libres);
    asegurar_bloques_libres();

    uint32_t* nro = malloc(sizeof(uint32_t));
    *nro = nro_bloque;
    list_add(bloques_libres, nro);

    pthread_mutex_unlock(&mutex_bloques_libres);
}

// Selecciona un hueco de la lista dada segun la estrategia configurada.
static t_hueco* elegir_hueco(t_list* lista, uint32_t tamanio) {
    bool worst = strcmp(config_kmemory->allocation_strategy, "WORST") == 0;
    t_hueco* elegido = NULL;

    for (int i = 0; i < list_size(lista); i++) {
        t_hueco* h = list_get(lista, i);
        if (h->tamanio < tamanio) continue;

        if (elegido == NULL ||
            (worst ? h->tamanio > elegido->tamanio : h->tamanio < elegido->tamanio))
            elegido = h;
    }

    return elegido;
}

// Reserva espacio para un segmento de 'tamanio' bytes en memoria principal,
// devolviendo la base asignada. No dispara compactacion.
// Precondicion: mutex_memoria tomado.
static bool asignar_espacio(uint32_t tamanio, uint32_t* base_out) {
    pthread_mutex_lock(&mutex_huecos);

    t_hueco* hueco = elegir_hueco(huecos, tamanio);
    if (hueco == NULL) {
        pthread_mutex_unlock(&mutex_huecos);
        return false;
    }

    *base_out = hueco->base;

    uint32_t base_resto = hueco->base + tamanio;
    uint32_t tam_resto = hueco->tamanio - tamanio;

    list_remove_element(huecos, hueco);
    free(hueco);

    if (tam_resto > 0) {
        t_hueco* resto = malloc(sizeof(t_hueco));
        resto->base = base_resto;
        resto->tamanio = tam_resto;
        list_add(huecos, resto);
        consolidar_huecos();
    }

    pthread_mutex_unlock(&mutex_huecos);
    return true;
}

// Verifica si los segmentos (lista de tamaños) entran en los huecos actuales
// sin necesidad de compactar. Simula la asignacion sobre una copia de huecos.
// Precondicion: mutex_memoria tomado.
static bool huecos_alcanzan(t_list* tamanios) {
    t_list* copia = list_create();

    pthread_mutex_lock(&mutex_huecos);
    for (int i = 0; i < list_size(huecos); i++) {
        t_hueco* h = list_get(huecos, i);
        t_hueco* nuevo = malloc(sizeof(t_hueco));
        nuevo->base = h->base;
        nuevo->tamanio = h->tamanio;
        list_add(copia, nuevo);
    }
    pthread_mutex_unlock(&mutex_huecos);

    bool alcanza = true;

    for (int i = 0; i < list_size(tamanios); i++) {
        uint32_t tamanio = *(uint32_t*) list_get(tamanios, i);
        t_hueco* hueco = elegir_hueco(copia, tamanio);

        if (hueco == NULL) {
            alcanza = false;
            break;
        }

        hueco->base += tamanio;
        hueco->tamanio -= tamanio;
    }

    list_destroy_and_destroy_elements(copia, free);
    return alcanza;
}

// Mueve un segmento desde memoria principal al SWAP y libera su espacio.
// Precondicion: mutex_memoria tomado.
static t_segmento_swap* mover_segmento_a_swap(uint32_t pid, t_segmento* seg) {
    uint32_t tamanio = seg->limite;
    uint32_t block_size = conexion_swap.block_size;

    void* buffer = malloc(tamanio);
    if (!leer_memoria_fisica(seg->base, buffer, tamanio)) {
        log_error(logger, "Suspension: no se pudo leer el segmento %d del pid %d", seg->id_segmento, pid);
        free(buffer);
        return NULL;
    }

    t_segmento_swap* seg_swap = malloc(sizeof(t_segmento_swap));
    seg_swap->pid = pid;
    seg_swap->id_segmento = seg->id_segmento;
    seg_swap->tamanio = tamanio;
    seg_swap->bloques = list_create();

    uint32_t restante = tamanio;
    uint32_t offset = 0;

    while (restante > 0) {
        uint32_t nro_bloque;
        if (!tomar_bloque_libre(&nro_bloque)) {
            log_error(logger, "Suspension: SWAP sin bloques libres para el pid %d", pid);
            // rollback de los bloques ya tomados de este segmento
            for (int i = 0; i < list_size(seg_swap->bloques); i++)
                liberar_bloque(*(uint32_t*) list_get(seg_swap->bloques, i));
            list_destroy_and_destroy_elements(seg_swap->bloques, free);
            free(seg_swap);
            free(buffer);
            return NULL;
        }

        uint32_t a_escribir = restante < block_size ? restante : block_size;
        escribir_bloque_swap(nro_bloque, (char*) buffer + offset, a_escribir);

        uint32_t* guardado = malloc(sizeof(uint32_t));
        *guardado = nro_bloque;
        list_add(seg_swap->bloques, guardado);

        restante -= a_escribir;
        offset += a_escribir;
    }

    free(buffer);

    // Liberar la memoria principal que ocupaba el segmento.
    bool _es_segmento(void* elem) {
        t_segmento_memoria* s = elem;
        return s->pid == pid && s->id_segmento == (uint32_t) seg->id_segmento;
    }

    pthread_mutex_lock(&mutex_segmentos);
    t_segmento_memoria* en_memoria = list_remove_by_condition(segmentos_memoria, _es_segmento);
    pthread_mutex_unlock(&mutex_segmentos);

    if (en_memoria != NULL) free(en_memoria);

    crear_hueco(seg->base, tamanio);

    return seg_swap;
}

bool suspender_proceso(uint32_t pid) {
    if (!hay_swap_conectado()) {
        log_error(logger, "Suspension: no hay SWAP conectado, no se puede suspender el pid %d", pid);
        return false;
    }

    pthread_mutex_lock(&mutex_memoria);

    t_contexto_ejecucion* contexto = buscar_contexto(pid);
    if (contexto == NULL) {
        log_error(logger, "Suspension: pid %d sin contexto", pid);
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    // Copiamos la tabla para iterar mientras la modificamos.
    pthread_mutex_lock(&mutex_tabla_segmentos);
    t_list* a_suspender = list_duplicate(contexto->tabla_segmentos);
    pthread_mutex_unlock(&mutex_tabla_segmentos);

    bool ok = true;

    for (int i = 0; i < list_size(a_suspender); i++) {
        t_segmento* seg = list_get(a_suspender, i);
        t_segmento_swap* seg_swap = mover_segmento_a_swap(pid, seg);

        if (seg_swap == NULL) {
            ok = false;
            break;
        }

        pthread_mutex_lock(&mutex_segmentos_swap);
        list_add(segmentos_swap, seg_swap);
        pthread_mutex_unlock(&mutex_segmentos_swap);
    }

    list_destroy(a_suspender);

    // La tabla de segmentos se regenera al des-suspender.
    pthread_mutex_lock(&mutex_tabla_segmentos);
    list_clean_and_destroy_elements(contexto->tabla_segmentos, free);
    pthread_mutex_unlock(&mutex_tabla_segmentos);

    pthread_mutex_unlock(&mutex_memoria);

    if (ok) log_info(logger, "## PID: %d - Proceso Suspendido", pid);
    return ok;
}

bool dessuspender_proceso(uint32_t pid) {
    pthread_mutex_lock(&mutex_memoria);

    t_contexto_ejecucion* contexto = buscar_contexto(pid);
    if (contexto == NULL) {
        log_error(logger, "Des-suspension: pid %d sin contexto", pid);
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    // Junto los segmentos en SWAP de este Proceso.
    bool _es_del_pid(void* elem) {
        return ((t_segmento_swap*) elem)->pid == pid;
    }

    pthread_mutex_lock(&mutex_segmentos_swap);
    t_list* mios = list_filter(segmentos_swap, _es_del_pid);
    pthread_mutex_unlock(&mutex_segmentos_swap);

    if (list_is_empty(mios)) {
        list_destroy(mios);
        pthread_mutex_unlock(&mutex_memoria);
        return true; // nada que restaurar
    }

    // ¿Entran todos sin disparar compactacion?
    t_list* tamanios = list_create();
    for (int i = 0; i < list_size(mios); i++) {
        uint32_t* t = malloc(sizeof(uint32_t));
        *t = ((t_segmento_swap*) list_get(mios, i))->tamanio;
        list_add(tamanios, t);
    }
    bool entran = huecos_alcanzan(tamanios);
    list_destroy_and_destroy_elements(tamanios, free);

    if (!entran) {
        list_destroy(mios);
        pthread_mutex_unlock(&mutex_memoria);
        return false;
    }

    uint32_t block_size = conexion_swap.block_size;

    for (int i = 0; i < list_size(mios); i++) {
        t_segmento_swap* seg_swap = list_get(mios, i);

        uint32_t base;
        if (!asignar_espacio(seg_swap->tamanio, &base)) {
            log_error(logger, "Des-suspension: sin espacio para el segmento %d del pid %d (inesperado)",
                      seg_swap->id_segmento, pid);
            list_destroy(mios);
            pthread_mutex_unlock(&mutex_memoria);
            return false;
        }

        // Reensamblar el segmento leyendo sus bloques de SWAP.
        void* buffer = malloc(seg_swap->tamanio);
        uint32_t offset = 0;

        for (int b = 0; b < list_size(seg_swap->bloques); b++) {
            uint32_t nro = *(uint32_t*) list_get(seg_swap->bloques, b);
            uint32_t leido = 0;
            void* datos = leer_bloque_swap(nro, &leido);

            uint32_t restante = seg_swap->tamanio - offset;
            uint32_t a_copiar = restante < block_size ? restante : block_size;
            if (datos != NULL) {
                memcpy((char*) buffer + offset, datos, a_copiar);
                free(datos);
            }

            liberar_bloque(nro);
            offset += a_copiar;
        }

        escribir_memoria_fisica(base, buffer, seg_swap->tamanio);
        free(buffer);

        // Reponer estructuras de memoria principal y tabla de segmentos.
        t_segmento_memoria* en_memoria = malloc(sizeof(t_segmento_memoria));
        en_memoria->pid = pid;
        en_memoria->id_segmento = seg_swap->id_segmento;
        en_memoria->tamanio = seg_swap->tamanio;
        en_memoria->base = base;

        pthread_mutex_lock(&mutex_segmentos);
        list_add(segmentos_memoria, en_memoria);
        pthread_mutex_unlock(&mutex_segmentos);

        t_segmento* en_tabla = malloc(sizeof(t_segmento));
        en_tabla->id_segmento = seg_swap->id_segmento;
        en_tabla->base = base;
        en_tabla->limite = seg_swap->tamanio;

        pthread_mutex_lock(&mutex_tabla_segmentos);
        list_add(contexto->tabla_segmentos, en_tabla);
        pthread_mutex_unlock(&mutex_tabla_segmentos);

        // Quitar el segmento de la administracion de SWAP.
        bool _es_este(void* elem) {
            return elem == seg_swap;
        }
        pthread_mutex_lock(&mutex_segmentos_swap);
        list_remove_by_condition(segmentos_swap, _es_este);
        pthread_mutex_unlock(&mutex_segmentos_swap);

        list_destroy_and_destroy_elements(seg_swap->bloques, free);
        free(seg_swap);
    }

    list_destroy(mios);

    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## PID: %d - Proceso Des-suspendido", pid);
    return true;
}

void finalizar_proceso_memoria(uint32_t pid) {
    pthread_mutex_lock(&mutex_memoria);

    // Liberar segmentos en memoria principal y devolver su espacio como huecos.
    bool _es_del_pid_mem(void* elem) {
        return ((t_segmento_memoria*) elem)->pid == pid;
    }

    t_list* en_memoria = list_create();
    t_segmento_memoria* sm;
    pthread_mutex_lock(&mutex_segmentos);
    while ((sm = list_remove_by_condition(segmentos_memoria, _es_del_pid_mem)) != NULL)
        list_add(en_memoria, sm);
    pthread_mutex_unlock(&mutex_segmentos);

    for (int i = 0; i < list_size(en_memoria); i++) {
        t_segmento_memoria* s = list_get(en_memoria, i);
        crear_hueco(s->base, s->tamanio);
    }
    list_destroy_and_destroy_elements(en_memoria, free);

    // Liberar segmentos que estuvieran en SWAP, devolviendo sus bloques.
    bool _es_del_pid_swap(void* elem) {
        return ((t_segmento_swap*) elem)->pid == pid;
    }

    t_list* en_swap = list_create();
    t_segmento_swap* ss;
    pthread_mutex_lock(&mutex_segmentos_swap);
    while ((ss = list_remove_by_condition(segmentos_swap, _es_del_pid_swap)) != NULL)
        list_add(en_swap, ss);
    pthread_mutex_unlock(&mutex_segmentos_swap);

    for (int i = 0; i < list_size(en_swap); i++) {
        t_segmento_swap* s = list_get(en_swap, i);
        for (int b = 0; b < list_size(s->bloques); b++)
            liberar_bloque(*(uint32_t*) list_get(s->bloques, b));
        list_destroy_and_destroy_elements(s->bloques, free);
        free(s);
    }
    list_destroy(en_swap);

    // Liberar el contexto de ejecucion y su tabla de segmentos.
    bool _mismo_pid_ctx(void* elem) {
        return ((t_contexto_ejecucion*) elem)->pid == pid;
    }

    pthread_mutex_lock(&mutex_contextos);
    t_contexto_ejecucion* contexto = list_remove_by_condition(contextos, _mismo_pid_ctx);
    pthread_mutex_unlock(&mutex_contextos);

    if (contexto != NULL) {
        list_destroy_and_destroy_elements(contexto->tabla_segmentos, free);
        free(contexto);
    }

    // Liberar el programa (instrucciones).
    bool _mismo_pid_prog(void* elem) {
        return ((t_programa*) elem)->pid == pid;
    }

    pthread_mutex_lock(&mutex_programas);
    t_programa* programa = list_remove_by_condition(programas, _mismo_pid_prog);
    pthread_mutex_unlock(&mutex_programas);

    if (programa != NULL) destruir_programa(programa);

    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## PID: %d - Proceso Finalizado", pid);
}
