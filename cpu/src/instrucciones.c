#include "instrucciones.h"

t_dictionary* dic_instrucciones;

void inicializar_diccionario(void) {
    // 5. Creamos el diccionario
    dic_instrucciones = dictionary_create();

    // 6. Cargamos las instrucciones y syscalls al diccionario
    dictionary_put(dic_instrucciones,"NOOP",);
    dictionary_put(dic_instrucciones, "SET", instruccion_SET);
    dictionary_put(dic_instrucciones,"SUM",);
    dictionary_put(dic_instrucciones,"SUB",);
    dictionary_put(dic_instrucciones,"JNZ",);
    dictionary_put(dic_instrucciones,"COPY_MEM",);
    dictionary_put(dic_instrucciones,"MOV_OUT",);
    dictionary_put(dic_instrucciones,"MOV_IN",);
    dictionary_put(dic_instrucciones,"MUTEX_CREATE",);
    dictionary_put(dic_instrucciones,"MUTEX_LOCK",);
    dictionary_put(dic_instrucciones,"MUTEX_UNLOCK",);
    dictionary_put(dic_instrucciones,"MEM_ALLOC",);
    dictionary_put(dic_instrucciones,"MEM_FREE",);
    dictionary_put(dic_instrucciones,"STDOUT",);
    dictionary_put(dic_instrucciones,"STDIN",);
    dictionary_put(dic_instrucciones,"INIT_PROC",);
    dictionary_put(dic_instrucciones,"EXIT",);
    dictionary_put(dic_instrucciones,"SLEEP", syscall_SLEEP);
}

void ejecutar_instruccion(char* nombre, char** parametros) {
    // 7. Buscamos la función en el diccionario
    t_instruccion func = dictionary_get(dic_instrucciones, nombre);
    
    // 8. Verificamos y ejecutamos
    if(func != NULL) {
        func(parametros);
    } else {
        printf("Instrucción %s no reconocida\n", nombre);
    }
}

// 9. Lógica real de las instrucciones
void instruccion_SET(char** parametros) {
    printf("Ejecutando SET con registro %s\n", parametros[0]);
    // Lógica para asignar el valor al registro
}

void syscall_SLEEP(char** parametros) {
    printf("Ejecutando SLEEP\n");
    // Lógica para pedirle al Kernel Scheduler que suspenda
}