#include "instrucciones.h"
#include "conexiones.h"
#include "main.h"


t_registros_cpu registros_cpu;

t_dictionary* dic_instrucciones;
t_dictionary* dic_registros;



void inicializar_diccionarios(void) {
    //  Creamos los diccionarios
    dic_instrucciones = dictionary_create();
    dic_registros = dictionary_create();

    // Cargamos las instrucciones y syscalls al diccionario de instucciones
    dictionary_put(dic_instrucciones,"NOOP",instruccion_NOOP);
    dictionary_put(dic_instrucciones,"SET",instruccion_SET);
    dictionary_put(dic_instrucciones,"SUM",instruccion_SUM);
    dictionary_put(dic_instrucciones,"SUB",instruccion_SUB);
    dictionary_put(dic_instrucciones,"JNZ",instruccion_JNZ);
    dictionary_put(dic_instrucciones,"COPY_MEM",intruccion_COPY_MEM);
    dictionary_put(dic_instrucciones,"MOV_OUT",instruccion_MOV_OUT);
    dictionary_put(dic_instrucciones,"MOV_IN",instruccion_MOV_IN);

   //SYSCALL
    dictionary_put(dic_instrucciones,"MUTEX_CREATE",instruccion_MUTEX_CREATE);
    dictionary_put(dic_instrucciones,"MUTEX_LOCK",instruccion_MUTEX_LOCK);
    dictionary_put(dic_instrucciones,"MUTEX_UNLOCK",instruccion_MUTEX_UNLOCK);
    dictionary_put(dic_instrucciones,"MEM_ALLOC",instruccion_MEM_ALLOC);
    dictionary_put(dic_instrucciones,"MEM_FREE",instruccion_MEM_FREE);
    dictionary_put(dic_instrucciones,"STDOUT",instruccion_STDOUT);
    dictionary_put(dic_instrucciones,"STDIN",instruccion_STDIN);
    dictionary_put(dic_instrucciones,"INIT_PROC",instruccion_INIT_PROC);
    dictionary_put(dic_instrucciones,"EXIT",instruccion_EXIT);
    dictionary_put(dic_instrucciones,"SLEEP", instruccion_SLEEP);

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

void actualizar_regitros(t_registros_cpu* nuevos_registros){
    registros_cpu.PC = nuevos_registros->PC;
    registros_cpu.AX = nuevos_registros->AX;
    registros_cpu.BX = nuevos_registros->BX;
    registros_cpu.CX = nuevos_registros->CX;
    registros_cpu.DX = nuevos_registros->DX;
    registros_cpu.EAX = nuevos_registros->EAX;
    registros_cpu.EBX = nuevos_registros->EBX;
    registros_cpu.ECX = nuevos_registros->ECX;
    registros_cpu.EDX = nuevos_registros->EDX;
    registros_cpu.SI = nuevos_registros->SI;
    registros_cpu.DI = nuevos_registros->DI;

}


void instruccion_JNZ(char** parametros){
    char* registro = parametros[0];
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
            valor_PC-=1;
            // *((uint32_t*) valor_PC hace que lo que se le iguale ,se meta directamente en el registro es decir que pisa su valor
            *((uint32_t*) valor_PC)=instruccion;
        }
    }
    else{
        uint8_t valor_registro= *((uint8_t*) dir_registro);
        if (valor_registro !=0){
            void* dir_PC=dictionary_get(dic_registros,"PC");
            uint32_t valor_PC= *((uint32_t*) dir_registro);
            valor_PC-=1;

            // *((uint32_t*) valor_PC hace que lo que se le iguale se meta, directamente en el registro es decir que pisa su valor
            *((uint32_t*) valor_PC)=instruccion;

        }

    }
}







void ejecutar_instruccion(char* nombre, char** parametros) {
    //  Buscamos la función  a ejecutar en el diccionario
    t_instruccion func = dictionary_get(dic_instrucciones, nombre);
    
    if(func != NULL) {
        func(parametros);
        registros_cpu.PC+=1;
        printf(nombre);
    } else {
        printf("Instrucción %s no reconocida\n", nombre);
    }
}


void instruccion_NOOP(char** parametros){
    if(parametros != NULL && parametros[0] != NULL ){
        return;
    }
}


void instruccion_SET(char** parametros) {
    char* registro = parametros[0];
    void* dir_registro=dictionary_get(dic_registros,registro);

    if(registro_32(registro)){
        uint32_t valor = (uint32_t)atoi(parametros[1]);
        *((uint32_t*) dir_registro)=valor;
    }
    else{
        uint8_t valor = (uint8_t)atoi(parametros[1]);
        *((uint8_t*) dir_registro)=valor;

    }


    
}

void instruccion_SUM(char** parametros){
    char* registro_destino = parametros[0];
    void* dir_registro_destino=dictionary_get(dic_registros,registro_destino);
    char* registro_origen = parametros[1];
    void* dir_registro_origen=dictionary_get(dic_registros,registro_origen);

    if(registro_32(registro_destino)) *((uint32_t*) dir_registro_destino) += *((uint32_t*) dir_registro_origen);
    else *((uint8_t*) dir_registro_destino) += *((uint8_t*) dir_registro_origen);
    
    


}

void instruccion_SUB(char** parametros){
    char* registro_destino = parametros[0];
    void* dir_registro_destino=dictionary_get(dic_registros,registro_destino);
    char* registro_origen = parametros[1];
    void* dir_registro_origen=dictionary_get(dic_registros,registro_origen);

    if(registro_32(registro_destino)) *((uint32_t*) dir_registro_destino) += *((uint32_t*) dir_registro_origen);
    else *((uint8_t*) dir_registro_destino) -= *((uint8_t*) dir_registro_origen);

}



void intruccion_COPY_MEM(char** paramertos){
    
    char* registro_tamanio=paramertos[0];
    
    void* dir_registro_tamanio=dictionary_get(dic_registros,registro_tamanio);
    void* dir_registro_SI=dictionary_get(dic_registros,"SI");
    void* dir_registro_DI=dictionary_get(dic_registros,"DI");

    uint32_t dir_logica_origen = *((uint32_t*) dir_registro_SI);
    uint32_t dir_logica_destino = *((uint32_t*) dir_registro_DI);


    uint32_t bytes_a_copiar;
    if (registro_32(registro_tamanio)) {
        bytes_a_copiar = *((uint32_t*) dir_registro_tamanio);
    } else {
        bytes_a_copiar = (uint32_t) *((uint8_t*) dir_registro_tamanio);
    }

    

// hasta aca hice de esta funcion porque no entiendo muy bien x donde seguir exactamente 



}

// No se como hacerlos :) x q no tengo idea de la memoria


void instruccion_MOV_IN(char** paramertos){
//MOV_IN (Registro Datos): Lee el valor de memoria correspondiente a la Dirección Lógica que se encuentra en el Registro SI y lo almacena en el Registro Datos.
}

void instruccion_MOV_OUT(char** paramertos){

//MOV_OUT (Registro Datos): Lee el valor del Registro Datos y lo escribe en la dirección física de memoria obtenida a partir de la Dirección Lógica almacenada en el Registro DI.
}

//funciones para las syscall
void instruccion_SLEEP(char** parametros) {
    char* syscall_completa = string_from_format("SLEEP %s", parametros[0]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_MUTEX_CREATE(char** parametros) {
    char* syscall_completa = string_from_format("MUTEX_CREATE %s", parametros[0]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_MUTEX_LOCK(char** parametros) {
    char* syscall_completa = string_from_format("MUTEX_LOCK %s", parametros[0]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_MEM_ALLOC(char** parametros) {
    char* syscall_completa = string_from_format("MEM_ALLOC %s", parametros[0], parametros[1]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_EXIT(char** parametros) {
    enviar_syscall(conexion_kernel_scheduler, pid, "EXIT");
}

void instruccion_MUTEX_UNLOCK(char** parametros) {
    char* syscall_completa = string_from_format("MUTEX_UNLOCK %s",parametros[0]);

    enviar_syscall(conexion_kernel_scheduler,pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_MEM_FREE(char** parametros) {
    char* syscall_completa = string_from_format("MEM_FREE %s",parametros[0]);

    enviar_syscall(conexion_kernel_scheduler,pid,syscall_completa);

    free(syscall_completa);
}

void instruccion_STDOUT(char** parametros) {
    char* syscall_completa = string_from_format("STDOUT %s",parametros[0],parametros[1]);

    enviar_syscall(conexion_kernel_scheduler,pid,syscall_completa);

    free(syscall_completa);
}

void instruccion_STDIN(char** parametros) {
    char* syscall_completa = string_from_format("STDIN %s",parametros[0],parametros[1]);

    enviar_syscall(conexion_kernel_scheduler,pid,syscall_completa);

    free(syscall_completa);
}

void instruccion_INIT_PROC(char** parametros) {
    char* syscall_completa = string_from_format("INIT_PROC %s",parametros[0],parametros[1]);

    enviar_syscall(conexion_kernel_scheduler,pid, syscall_completa);

    free(syscall_completa);
}

