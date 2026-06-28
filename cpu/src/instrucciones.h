
#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <commons/collections/dictionary.h>
#include <stdio.h>
#include <stdlib.h>
#include <utils/protocolo.h>
#include <utils/serializacion.h>
#include <string.h>

//Creo un nuevo tipo llamado t_instruccion, que representa una función que recibe char** y no retorna nada
typedef void (*t_instruccion)(char** parametros);

// . Diccionarios globales para las instrucciones
extern t_dictionary* dic_instrucciones;
extern t_dictionary* dic_registros;
extern t_registros_cpu registros_cpu;

// . Funciones principales
void inicializar_diccionarios(void);
bool ejecutar_instruccion(char* nombre, char** parametros);
bool instruccion_devuelve_control(char* nombre);
void actualizar_regitros(t_registros_cpu* nuevos_registros);

// . instrucciones 
void instruccion_SET(char** parametros);
void syscall_SLEEP(char** parametros);
void instruccion_NOOP(char** parametros);
bool registro_32(char*);
void instruccion_JNZ(char** paramertos);
void instruccion_SUM(char** paramertos);
void instruccion_SUB(char** paramertos);
void intruccion_COPY_MEM(char** paramertos);
void instruccion_MOV_OUT(char** paramertos);
void instruccion_MOV_IN(char** paramertos);

void instruccion_SLEEP(char** parametros);
void instruccion_MUTEX_CREATE(char** parametros);
void instruccion_MUTEX_LOCK(char** parametros);
void instruccion_MEM_ALLOC(char** parametros);
void instruccion_EXIT(char** parametros);
void instruccion_MUTEX_UNLOCK(char** parametros);
void instruccion_MEM_FREE(char** parametros) ;
void instruccion_STDOUT(char** parametros) ;
void instruccion_STDIN(char** parametros);
void instruccion_INIT_PROC(char** parametros);


#endif
