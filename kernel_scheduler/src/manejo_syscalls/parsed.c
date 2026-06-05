#include "parsed.h"

parsed_syscall_t* crear_syscall(char* syscall_string) {
    parsed_syscall_t* syscall = malloc(sizeof(parsed_syscall_t));
    syscall->name = NULL;
    
    for (int i = 0; i < MAX_PARAMS; i++) {
        syscall->params[i] = NULL;
    }

    char* token = strtok(syscall_string, " ");

    if (token == NULL) 
        return syscall;

    syscall->name = token;

    for (int i = 0; i < MAX_PARAMS; i++) {
        token = strtok(syscall_string, " ");
        if (token == NULL) break;

        syscall->params[i] = token;
    }

    return syscall;
}