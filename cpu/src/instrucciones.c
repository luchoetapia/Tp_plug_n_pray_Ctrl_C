#include "instrucciones.h"

t_registros_cpu registros_cpu;

t_dictionary* dic_instrucciones;
t_dictionary* dic_registros;

void inicializar_diccionarios(void) {
    //  Creamos los diccionarios
    dic_instrucciones = dictionary_create();
    dic_registros = dictionary_create();

    // Cargamos las instrucciones y syscalls al diccionario de instucciones
    dictionary_put(dic_instrucciones,"NOOP",instruccion_NOOP);
    dictionary_put(dic_instrucciones, "SET", instruccion_SET);
    dictionary_put(dic_instrucciones,"SUM",);
    dictionary_put(dic_instrucciones,"SUB",);
    dictionary_put(dic_instrucciones,"JNZ",instruccion_JNZ);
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


    // Cargamos los  diccionario de registros

    dictionary_put(dic_registros, "PC", (void*)&(registros_cpu.PC));
    dictionary_put(dic_registros, "AX", (void*)&(registros_cpu.AX));
    dictionary_put(dic_registros, "BX", (void*)&(registros_cpu.BX));
    dictionary_put(dic_registros, "CX", (void*)&(registros_cpu.CX));
    dictionary_put(dic_registros, "DX", (void*)&(registros_cpu.DX));
    dictionary_put(dic_registros, "EAX", (void*)&(registros_cpu.EAX));
    dictionary_put(dic_registros, "EBX", (void*)&(registros_cpu.EBX));
    dictionary_put(dic_registros, "ECX", (void*)&(registros_cpu.ECX));
    dictionary_put(dic_registros, "EDX", (void*)&(registros_cpu.EDX));
    dictionary_put(dic_registros, "SI", (void*)&(registros_cpu.SI));
    dictionary_put(dic_registros, "DI", (void*)&(registros_cpu.DI));


}

bool registro_32( char * nombre_reg){
    return strlen(nombre_reg) == 3 || strcmp(nombre_reg, "PC") == 0 || strcmp(nombre_reg, "SI") == 0 || strcmp(nombre_reg, "DI") == 0;
}



void instruccion_JNZ(char** paramertos){
    char* registro = paramertos[0];
    uint32_t instruccion = (uint32_t)atoi(parametros[1]);
    void* dir_registro=dictionary_get(dic_registros,registro);
       


    if (dir_registro == NULL) {
        printf("Error: Registro %s no existe\n", registro);
        return;
    }

    if(registro_32(registro)){
        uint32_t valor_registro= *((uint32_t*) dir_registro);
        if (valor_registro !=0){
            void* dir_PC=dictionary_get(dic_registros,"PC");
            uint32_t valor_PC= *((uint32_t*) dir_registro);
            // *((uint32_t*) valor_PC hace que lo que se le iguale se meta directamente en el registro es decir que pisa su valor
            *((uint32_t*) valor_PC=instruccion;
        }
    }
    else{
        uint8_t valor_registro= *((uint8_t*) dir_registro);
        if (valor_registro !=0){
            void* dir_PC=dictionary_get(dic_registros,"PC");
            uint32_t valor_PC= *((uint32_t*) dir_registro);
            // *((uint32_t*) valor_PC hace que lo que se le iguale se meta directamente en el registro es decir que pisa su valor
            *((uint32_t*) valor_PC=instruccion;

        }

    }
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


void instruccion_NOOP(char** parametros){
    if(parametros != NULL && parametros[0] != NULL ){
        return
    }
}


void instruccion_SET(char** parametros) {
    printf("Ejecutando SET con registro %s\n", parametros[0]);
    

    
}

void syscall_SLEEP(char** parametros) {
    printf("Ejecutando SLEEP\n");
    // Lógica para pedirle al Kernel Scheduler que suspenda
}