#ifndef PARSED_H
#define PARSED_H

#define MAX_PARAMS 2

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    char* name;
    char* params[MAX_PARAMS];
} parsed_syscall_t;

parsed_syscall_t* crear_syscall(char* syscall_string);

#endif