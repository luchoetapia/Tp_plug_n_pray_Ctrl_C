#include "planificador/pcb.h"

uint32_t contador_pid = 0;
const char* nombre_estado[] = {
    "NEW", "READY", "EXEC", "BLOCK", "SUSP. BLOCK", "SUSP. READY", "EXIT"
};

t_list* lista_pcb;
pthread_mutex_t mutex_lista_pcb = PTHREAD_MUTEX_INITIALIZER;

void iniciar_lista_pcb() {
    lista_pcb = list_create();
}

t_pcb* crear_pcb(char* path, uint32_t prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));

    pcb->pid = contador_pid;
    pcb->estado = NEW;
    pcb->path = strdup(path);
    pcb->prioridad = prioridad;
    pcb -> rafaga = 0;
    pcb->stdin_pendiente = NULL;
    logear_info("## (%d) Se crea el proceso - Estado: NEW", contador_pid);

    contador_pid++;

    // Se registra en la lista global de PCBs para que obtener_por_pid lo encuentre.
    pthread_mutex_lock(&mutex_lista_pcb);
    list_add(lista_pcb, pcb);
    pthread_mutex_unlock(&mutex_lista_pcb);

    return pcb;
}

void destruir_pcb(t_pcb* pcb) {
    if (pcb == NULL) return;
    free(pcb->path);
    if (pcb->stdin_pendiente != NULL) {
        free(pcb->stdin_pendiente->msg);
        free(pcb->stdin_pendiente);
    }
    free(pcb);
}

t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado) {
    t_estado estado_viejo = pcb -> estado;
    pcb -> estado = nuevo_estado;

    logear_info("## (%d) Pasa del estado %s al estado %s", pcb -> pid, nombre_estado[estado_viejo], nombre_estado[nuevo_estado]);

    return pcb;
}

t_pcb* obtener_por_pid(uint32_t pid) {
    t_pcb* encontrado = NULL;

    pthread_mutex_lock(&mutex_lista_pcb);
    t_list_iterator* it = list_iterator_create(lista_pcb);
    while (list_iterator_has_next(it)) {
        t_pcb* pcb = list_iterator_next(it);
        if (pcb->pid == pid) {
            encontrado = pcb;
            break;
        }
    }
    list_iterator_destroy(it);
    pthread_mutex_unlock(&mutex_lista_pcb);

    return encontrado;
}

void cambiar_prioridad(uint32_t pid, uint32_t nueva_prioridad) {
    t_pcb* pcb = obtener_por_pid(pid);
    if (pcb == NULL) return;

    uint32_t prioridad_anterior = pcb->prioridad;
    if (prioridad_anterior == nueva_prioridad) return;

    pcb->prioridad = nueva_prioridad;

    logear_info("## %d Cambio de prioridad: %d - %d", pid, prioridad_anterior, nueva_prioridad);
}
