#ifndef SERIALIZACION_H
#define SERIALIZACION_H

#include "protocolo.h"

#include <string.h>
#include "utils/socket.h"
#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>
#include <commons/collections/list.h>

t_paquete* crear_paquete(op_code codigo);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket);
void eliminar_paquete(t_paquete* paquete);

void* recibir_buffer(int* size, int socket);
int recibir_operacion(int socket);

void enviar_handshake(int socket, char* nombre);
void enviar_mensaje(int socket, char* mensaje);
void enviar_identificacion_modulo(int socket, t_modulo modulo);

char* recibir_string(int socket);
t_modulo recibir_modulo(int socket);

void enviar_identificacion_cpu(int socket, char* id);
t_modulo recibir_identificacion_cpu(int socket, char** id);

void enviar_info_memory_stick(int socket,char* ip, char* puerto, uint32_t tamanio); 
void recibir_info_memory_stick(int socket, char** ip, char** puerto, uint32_t* tamanio);

void enviar_pedido_instruccion(int socket, uint32_t pid, int pc);
void recibir_pedido_instruccion(int socket, uint32_t *pid, int* pc);

void enviar_instruccion(int socket, uint32_t pid, int pc, char* instruccion);
char* recibir_instruccion(int socket, uint32_t* pid, int* pc);

void recibir_buffer_dummy(int socket);
void enviar_ok(int socket);
bool recibir_ok(int socket);
void enviar_error(int socket);

void enviar_crear_proceso(int socket, uint32_t pid, char* path);
void recibir_crear_proceso(int socket, uint32_t *pid, char** path);

void enviar_check_memoria(int socket, uint32_t pid);
void recibir_check_memoria(int socket, uint32_t *pid);

void enviar_respuesta_memoria(int socket, bool ok);
int recibir_respuesta_memoria(int socket);

// Respuesta a un MEM_ALLOC: informa si el segmento se pudo crear (true) o si no
// habia espacio (false). Se lee con recibir_respuesta_memoria.
void enviar_respuesta_mem_alloc(int socket, bool exito);

void enviar_pedido_contexto(int socket, uint32_t pid);
uint32_t recibir_pedido_contexto(int socket);

void enviar_contexto(int socket, t_contexto_ejecucion* contexto);
t_contexto_ejecucion* recibir_contexto(int socket);

void enviar_pid(int socket, uint32_t pid);
uint32_t recibir_pid(int socket);

void enviar_syscall(int socket, uint32_t pid, char* syscall_completa);
void recibir_syscall(int socket, uint32_t* pid, char** syscall_completa);

void enviar_notificacion_memoria_disponible(int socket);
void enviar_notificacion_memoria_corrupta(int socket);

void enviar_write_memory_stick(int socket, uint32_t offset, void* datos, uint32_t tamanio);
void recibir_write_memory_stick(int socket, uint32_t* offset, uint32_t* tamanio, void** datos);
void enviar_read_memory_stick(int socket, uint32_t offset, uint32_t tamanio);
void recibir_read_memory_stick(int socket, uint32_t* offset, uint32_t* tamanio);
void enviar_respuesta_read_memory_stick(int socket, void* datos, uint32_t tamanio);
void* recibir_respuesta_read_memory_stick(int socket, uint32_t* tamanio);

void comienzo_compactacion(int socket);
void fin_compactacion(int socket);

void pedido_segment_max_size(int socket);
void enviar_segment_max_size(int socket, uint32_t seg_max_size);
uint32_t recibir_segment_max_size(int socket);


void enviar_proceso_a_ejecutar(int socket, uint32_t pid);

void enviar_proceso_fin_quantum(int socket, uint32_t pid, t_motivo_desalojo motivo);
void recibir_proceso_fin_quantum(int socket, uint32_t* pid, t_motivo_desalojo* motivo);

void enviar_interrupcion(int socket, t_motivo_desalojo motivo);
t_motivo_desalojo recibir_motivo_desalojo(int socket);

void enviar_respuesta_dessuspension(int socket, bool entro);
void enviar_stdout_a_scheduler(int socket, char* datos, int tamanio);

#endif