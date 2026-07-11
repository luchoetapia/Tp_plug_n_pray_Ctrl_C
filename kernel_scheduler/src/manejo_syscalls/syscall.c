#include "syscall.h"

t_dictionary* diccionario_syscalls;

void iniciar_dic_syscalls() {
    diccionario_syscalls = dictionary_create();

    dictionary_put(diccionario_syscalls, "EXIT", exit_func);
    dictionary_put(diccionario_syscalls, "SEG_FAULT", seg_fault_func);
    dictionary_put(diccionario_syscalls, "SLEEP", sleep_func);
    dictionary_put(diccionario_syscalls, "STDIN", stdin_func);
    dictionary_put(diccionario_syscalls, "STDOUT", stdout_func);
    dictionary_put(diccionario_syscalls, "MUTEX_CREATE", crear_mutex_func);
    dictionary_put(diccionario_syscalls, "MUTEX_LOCK", bloquear_mutex_func);
    dictionary_put(diccionario_syscalls, "MUTEX_UNLOCK", liberar_mutex_func);
    dictionary_put(diccionario_syscalls, "MEM_ALLOC", mem_alloc_func);
    dictionary_put(diccionario_syscalls, "MEM_FREE", mem_free_func);
    dictionary_put(diccionario_syscalls, "INIT_PROC", iniciar_proceso_func);
}

void* manejo_syscall(void* arg) {
    params_manejo_syscall* params = (params_manejo_syscall*) arg;
    uint32_t pid = params->pid;
    int socket = params -> socket;
    char* syscall_string = params->syscall_string;
    free(params);

    parsed_syscall_t* syscall = crear_syscall(syscall_string);
    syscall_func func = dictionary_get(diccionario_syscalls, syscall -> name);
    
    if (func != NULL)
        func(pid, socket, syscall);
    else
        logear_error("No se encontró la función para la syscall: %s", syscall->name);
    
    free(syscall);
    free(syscall_string);
    return NULL;
}

void exit_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    exec_a_exit(pid, "EXIT");
    liberar_cpu(&socket_cpu);
    ready_a_exec();
    reintentar_mem_alloc_pendientes();
}

void seg_fault_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    exec_a_exit(pid, "SEG_FAULT");
    liberar_cpu(&socket_cpu);
    ready_a_exec();
    reintentar_mem_alloc_pendientes();
}

void iniciar_proceso_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* path = syscall->params[0];
    char* prioridad_string = syscall->params[1];
    uint32_t prioridad = atoi(prioridad_string);

    nuevo_proceso(path, prioridad);
    new_a_ready();
    ready_a_exec();
}

void sleep_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    exec_a_block(pid);
    liberar_cpu(&socket_cpu);
    ready_a_exec();
    
    char* time_param = syscall -> params[0];
    int time = atoi(time_param);
    llamar_io_sleep(pid, time);
}

void stdin_func(uint32_t pid,int socket_cpu, parsed_syscall_t* syscall) {
    exec_a_block(pid);
    liberar_cpu(&socket_cpu);
    ready_a_exec();

    char* direccion_logica_param = syscall -> params[0];
    char* size_param = syscall -> params[1];

    int size = atoi(size_param);
    uint32_t direccion_logica = (uint32_t)strtoul(direccion_logica_param, NULL, 10);

    llamar_io_stdin(pid, size, direccion_logica);
}

void stdout_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    exec_a_block(pid);
    liberar_cpu(&socket_cpu);
    ready_a_exec();

    char* direccion_logica_param = syscall -> params[0];
    char* size_param = syscall -> params[1];

    int size = atoi(size_param);
    uint32_t direccion_logica = (uint32_t)strtoul(direccion_logica_param, NULL, 10);

    llamar_io_stdout(pid, size, direccion_logica);
}

void crear_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* nombre_mutex = syscall -> params[0];
    crear_mutex(nombre_mutex);
}

void bloquear_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* nombre_mutex = syscall -> params[0];
    bloquear_mutex(pid, socket_cpu, nombre_mutex);
}

void liberar_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* nombre_mutex = syscall -> params[0];
    liberar_mutex(pid, nombre_mutex);
}

void mem_alloc_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* id_segmento_param = syscall -> params[0];
    char* size_param = syscall -> params[1];

    uint32_t id_segmento = (uint32_t)strtoul(id_segmento_param, NULL, 10);
    int size = atoi(size_param);

    // Si no habia espacio, el Proceso no puede avanzar: se bloquea esperando
    // memoria (se libera la CPU) y reintentara el mismo MEM_ALLOC cuando otro
    // Proceso libere/suspenda segmentos, sin re-ejecutar la instruccion.
    if (!ejecutar_mem_alloc(pid, id_segmento, size, socket_cpu)) {
        bloquear_por_falta_memoria(pid, id_segmento, size);
        liberar_cpu(&socket_cpu);
        ready_a_exec();
    }
}

void mem_free_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall) {
    char* id_segmento_param = syscall -> params[0];
    uint32_t id_segmento = (uint32_t)strtoul(id_segmento_param, NULL, 10);

    ejecutar_mem_free(pid, id_segmento, socket_cpu);

    // El MEM_FREE libero un segmento: puede alcanzar para un Proceso en espera.
    reintentar_mem_alloc_pendientes();
}
