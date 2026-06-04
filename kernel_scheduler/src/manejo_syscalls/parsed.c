#include "parsed.h"

parsed_syscall_t* crear_syscall(char* syscall_string) {
    parsed_syscall_t* syscall = malloc(sizeof(parsed_syscall_t));
    syscall->NAME = NULL;
    
    for (int i = 0; i < MAX_PARAMS; i++) {
        syscall->params[i] = NULL;
    }

    char* token = strtok(syscall_string, " ");

    if (token == NULL) {
        syscall->"Indefinido";
        return syscall;
    }

    syscall->name = token;

    for (int i = 0; i < MAX_PARAMS; i++) {
        token = strtok(syscall_string, " ");
        if (token == NULL) break;

        syscall->param[i] = token;
    }

    return syscall;
}