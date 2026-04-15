#ifndef SOCKETS_H
#define SOCKETS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>

int iniciar_servidor(char* puerto);
int esperar_cliente(int socket_servidor);
int crear_conexion(char* ip, char* puerto);
void liberar_conexion(int socket_cliente);

#endif