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

void destruir_programa(t_programa *programa)
{
    list_destroy_and_destroy_elements(programa->instrucciones, free);
    free(programa);
}