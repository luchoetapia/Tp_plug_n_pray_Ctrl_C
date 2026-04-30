
#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <commons/collections/dictionary.h>
#include <stdio.h>
#include <stdlib.h>
#include <utils/protocolo.h>
#include <string.h>

// 1. Definimos un tipo de dato que es un puntero a función
//Creo un nuevo tipo llamado t_instruccion, que representa una función que recibe char** y no retorna nada
typedef void (*t_instruccion)(char** parametros);

// 2. Diccionario global para las instrucciones
extern t_dictionary* dic_instrucciones;
extern t_dictionary* dic_registros;
extern t_registros_cpu registros_cpu;

// 3. Funciones principales
void inicializar_diccionarios(void);
void ejecutar_instruccion(char* nombre, char** parametros);

// 4. Prototipos de las instrucciones del TP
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



#endif
