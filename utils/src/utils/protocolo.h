#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <stdint.h>
#include <stdlib.h>
#include <commons/collections/list.h>

// Identifica qué módulo se está conectando.
typedef enum {
    MODULO_KERNEL_SCHEDULER = 1,
    MODULO_KERNEL_MEMORY,
    MODULO_CPU,
    MODULO_MEMORY_STICK,
    MODULO_IO,
    MODULO_SWAP
} t_modulo;

// Códigos de operación del protocolo.
typedef enum {
    OP_HANDSHAKE = 1,
    OP_MENSAJE,
    OP_IDENTIFICACION_MODULO,
    OP_OK,
    OP_ERROR,
    OP_NUEVO_MEMORY_STICK,
    OP_ENVIAR_PID,
    OP_SYSCALL,
    OP_INTERRUPCION,
    OP_CONTEXTO_EJECUCION,
    OP_ACTUALIZAR_CONTEXTO,
    OP_INSTRUCCION,
    OP_CREAR_PROCESO,
    OP_FINALIZAR_PROCESO,
    OP_IO_SLEEP,
    OP_IO_STDIN,
    OP_IO_STDOUT,
    OP_MEM_READ,
    OP_MEM_WRITE,
    OP_MEM_ALLOC,
    OP_MEM_FREE,
    OP_IO,
    
    OP_IO_FIN,
    OP_PEDIR_INSTRUCCION,
    OP_MEM_CHECK,
    OP_MEM_RESPUESTA,
    OP_TIPO_IO,
    OP_MEM_DISPONIBLE,
    OP_PASO_MUTEX,
    OP_DESALOJO,
    OP_INIT_COMPACT,
    OP_END_COMPACT,
    OP_SEG_MAX_SIZE,
    OP_FIN_QUANTUM,
    OP_SEG_FAULT,

    OP_SUSPENDER_PROCESO,
    OP_DESSUSPENDER_PROCESO,
    OP_SWAP_INFO,
    OP_SWAP_BLOCK_WR,
    OP_SWAP_BLOCK_RD,
    OP_MEM_CORRUPTA

} op_code;

typedef struct {
    int codigo_operacion;
    int size;
    void* stream;
} t_paquete;

// Estructura base de registros para CPU.
typedef struct {
    uint32_t PC;
    uint8_t AX;
    uint8_t BX;
    uint8_t CX;
    uint8_t DX;
    uint32_t EAX;
    uint32_t EBX;
    uint32_t ECX;
    uint32_t EDX;
    uint32_t SI;
    uint32_t DI;
} t_registros_cpu;


typedef struct {
    int id_segmento;
    uint32_t base;
    uint32_t limite;
} t_segmento;

typedef struct {
    uint32_t pid;
    t_registros_cpu registros;
    t_list* tabla_segmentos;
} t_contexto_ejecucion;




//tipos de io
typedef enum tipo_io {
    IO_STDIN,
    IO_STDOUT,
    IO_SLEEP
} tipo_io;

typedef enum {
    MOTIVO_DESALOJO_QUANTUM = 1,
    MOTIVO_DESALOJO_PRIORIDAD,
    MOTIVO_DESALOJO_COMPACTACION
} t_motivo_desalojo;
#endif