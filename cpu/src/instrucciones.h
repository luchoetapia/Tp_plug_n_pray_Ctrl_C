#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <commons/collections/dictionary.h>
#include <stdio.h>
#include <stdlib.h>

// 1. Definimos un tipo de dato que es un puntero a función
//Creo un nuevo tipo llamado t_instruccion, que representa una función que recibe char** y no retorna nada
typedef void (*t_instruccion)(char** parametros);

// 2. Diccionario global para las instrucciones
extern t_dictionary* dic_instrucciones;

// 3. Funciones principales
void inicializar_diccionario(void);
void ejecutar_instruccion(char* nombre, char** parametros);

// 4. Prototipos de las instrucciones del TP
void instruccion_SET(char** parametros);
void syscall_SLEEP(char** parametros);

#endif