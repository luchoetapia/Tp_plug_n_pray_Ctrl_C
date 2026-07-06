#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <commons/collections/dictionary.h>

#include "manejo_syscalls/parsed.h"
#include "planificador/planificador.h"
#include "manejo_syscalls/manejo_io/sleep.h"
#include "manejo_syscalls/manejo_io/stdin.h"
#include "manejo_syscalls/manejo_io/stdout.h"
#include "manejo_syscalls/mutex/mutex.h"
#include "manejo_syscalls/mem_syscalls/mem_syscalls.h"

typedef struct {
    uint32_t pid;
    int socket;
    char* syscall_string;
} params_manejo_syscall;

typedef void (*syscall_func)(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
extern t_dictionary* dic_syscalls;

void iniciar_dic_syscalls();
void* manejo_syscall(void* arg);

void exit_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void seg_fault_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void iniciar_proceso_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);

// Manejo IO
void sleep_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void stdin_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void stdout_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);

// Mutex
void crear_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void bloquear_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void liberar_mutex_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);

// Memoria
void mem_alloc_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
void mem_free_func(uint32_t pid, int socket_cpu, parsed_syscall_t* syscall);
#endif