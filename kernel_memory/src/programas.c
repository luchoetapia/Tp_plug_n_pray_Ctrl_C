#include <programas.h>

char *obtener_instruccion(uint32_t pid, int pc)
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

t_programa *buscar_programa(uint32_t pid)
{
    bool _mismo_pid(void *elem)
    {
        return ((t_programa *)elem)->pid == pid;
    }

    return list_find(programas, _mismo_pid);
}

t_programa *cargar_programa(uint32_t pid, char *path)
{
    FILE *file = fopen(path, "r");
    if (!file)
        return NULL;

    t_programa *programa = malloc(sizeof(t_programa));
    programa->pid = pid;
    programa->instrucciones = list_create();

    char *line = NULL;
    size_t len = 0;

    while (getline(&line, &len, file) != -1)
    {
        // guardo cada linea en una lista de instrucciones así me ahorro tener que leer el archivo luego
        line[strcspn(line, "\n")] = 0;

        list_add(programa->instrucciones, strdup(line));
    }

    free(line);
    fclose(file);

    programa->tamanio_estimado = calcular_tamanio_programa(programa->instrucciones);

    return programa;
}

void guardar_programa(t_programa *programa)
{
    pthread_mutex_lock(&mutex_programas);
    list_add(programas, programa);
    pthread_mutex_unlock(&mutex_programas);
}

int calcular_tamanio_programa(t_list *instrucciones)
{
    int total = 0;

    for (int i = 0; i < list_size(instrucciones); i++)
    {
        char *instr = list_get(instrucciones, i);
        total += strlen(instr) + 1; // +1 por '\0'
    }

    return total;
}

bool hay_memoria_suficiente(int tamanio)
{
    pthread_mutex_lock(&mutex_memoria);

    int libre = memoria_total - memoria_usada;
    bool alcanza = libre >= tamanio;

    pthread_mutex_unlock(&mutex_memoria);

    return alcanza;
}

void reservar_memoria(int tamanio)
{
    pthread_mutex_lock(&mutex_memoria);
    memoria_usada += tamanio;
    pthread_mutex_unlock(&mutex_memoria);
}

void destruir_programa(t_programa *programa)
{
    list_destroy_and_destroy_elements(programa->instrucciones, free);
    free(programa);
}

t_contexto_ejecucion *buscar_contexto(uint32_t pid)
{
    bool _mismo_pid(void *elem)
    {
        return ((t_contexto_ejecucion *)elem)->pid == pid;
    }

    pthread_mutex_lock(&mutex_contextos);
    t_contexto_ejecucion *ctx = list_find(contextos, _mismo_pid);
    pthread_mutex_unlock(&mutex_contextos);

    return ctx;
}

void actualizar_contexto(t_contexto_ejecucion *nuevo)
{
    t_contexto_ejecucion *viejo = buscar_contexto(nuevo->pid);

    pthread_mutex_lock(&mutex_contextos);

    if (viejo != NULL)
    {
        viejo->registros = nuevo->registros;
        free(nuevo);
    }
    else
    {
        list_add(contextos, nuevo);
    }

    pthread_mutex_unlock(&mutex_contextos);
}

t_contexto_ejecucion *crear_contexto_inicial(uint32_t pid)
{
    t_contexto_ejecucion *contexto = malloc(sizeof(t_contexto_ejecucion));

    contexto->pid = pid;
    memset(&contexto->registros, 0, sizeof(t_registros_cpu));
    contexto->tabla_segmentos = list_create();

    return contexto;
}

void guardar_contexto(t_contexto_ejecucion *contexto)
{
    pthread_mutex_lock(&mutex_contextos);
    list_add(contextos, contexto);
    pthread_mutex_unlock(&mutex_contextos);
}