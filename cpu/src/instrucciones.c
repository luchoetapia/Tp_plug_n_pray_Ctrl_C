#include "instrucciones.h"
#include "conexiones.h"
#include "main.h"
#include "mmu.h"
#include "memoria_cpu.h"

t_registros_cpu registros_cpu;

t_dictionary* dic_instrucciones;
t_dictionary* dic_registros;

// Marca que la instruccion actual produjo un Segmentation Fault. Solo la usa el
// hilo de ejecucion (gestionar_kernel_memory), asi que no necesita sincronizacion.
static bool hubo_seg_fault = false;

// Devuelve el Proceso al Kernel Scheduler para que lo finalice con motivo SEG_FAULT
// (MMU, enunciado p.22). Reutiliza el canal de syscalls: el KS lo trata como EXIT.
static void notificar_seg_fault(void) {
    hubo_seg_fault = true;
    enviar_syscall(conexion_kernel_scheduler, pid, "SEG_FAULT");
}

void inicializar_diccionarios(void) {
    // Creamos los diccionarios
    dic_instrucciones = dictionary_create();
    dic_registros = dictionary_create();

    // Cargamos las instrucciones y syscalls al diccionario de instrucciones
    dictionary_put(dic_instrucciones, "NOOP", instruccion_NOOP);
    dictionary_put(dic_instrucciones, "SET", instruccion_SET);
    dictionary_put(dic_instrucciones, "SUM", instruccion_SUM);
    dictionary_put(dic_instrucciones, "SUB", instruccion_SUB);
    dictionary_put(dic_instrucciones, "JNZ", instruccion_JNZ);
    dictionary_put(dic_instrucciones, "COPY_MEM", intruccion_COPY_MEM);
    dictionary_put(dic_instrucciones, "MOV_OUT", instruccion_MOV_OUT);
    dictionary_put(dic_instrucciones, "MOV_IN", instruccion_MOV_IN);

    // SYSCALLS
    dictionary_put(dic_instrucciones, "MUTEX_CREATE", instruccion_MUTEX_CREATE);
    dictionary_put(dic_instrucciones, "MUTEX_LOCK", instruccion_MUTEX_LOCK);
    dictionary_put(dic_instrucciones, "MUTEX_UNLOCK", instruccion_MUTEX_UNLOCK);
    dictionary_put(dic_instrucciones, "MEM_ALLOC", instruccion_MEM_ALLOC);
    dictionary_put(dic_instrucciones, "MEM_FREE", instruccion_MEM_FREE);
    dictionary_put(dic_instrucciones, "STDOUT", instruccion_STDOUT);
    dictionary_put(dic_instrucciones, "STDIN", instruccion_STDIN);
    dictionary_put(dic_instrucciones, "INIT_PROC", instruccion_INIT_PROC);
    dictionary_put(dic_instrucciones, "EXIT", instruccion_EXIT);
    dictionary_put(dic_instrucciones, "SLEEP", instruccion_SLEEP);

    // Cargamos los diccionario de registros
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

bool registro_32(char* nombre_reg) {
    return strlen(nombre_reg) == 3 || strcmp(nombre_reg, "PC") == 0 || strcmp(nombre_reg, "SI") == 0 || strcmp(nombre_reg, "DI") == 0;
}

// Resuelve un operando de instruccion a su valor numerico: si es un registro
// devuelve su contenido (respetando el ancho); si no, lo interpreta como literal.
uint32_t resolver_operando(char* operando) {
    void* dir_registro = dictionary_get(dic_registros, operando);
    if (dir_registro == NULL)
        return (uint32_t)strtoul(operando, NULL, 10);

    if (registro_32(operando))
        return *((uint32_t*) dir_registro);
    else
        return *((uint8_t*) dir_registro);
}

void actualizar_regitros(t_registros_cpu* nuevos_registros) {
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

void instruccion_JNZ(char** parametros) {
    char* registro = parametros[0];
    uint32_t instruccion = (uint32_t)atoi(parametros[1]);
    void* dir_registro = dictionary_get(dic_registros, registro);

    if (dir_registro == NULL) {
        printf("Error: Registro %s no existe\n", registro);
        return;
    }

    // Buscamos la dirección real del PC en el diccionario
    uint32_t* dir_PC = (uint32_t*)dictionary_get(dic_registros, "PC");

    if (registro_32(registro)) {
        uint32_t valor_registro = *((uint32_t*) dir_registro);
        if (valor_registro != 0) {
            // Como al terminar la instrucción en ejecutar_instruccion se le suma 1 al PC, 
            // le restamos 1 para compensar el avance automático del ciclo de instrucción.
            *dir_PC = instruccion - 1;
        }
    } else {
        uint8_t valor_registro = *((uint8_t*) dir_registro);
        if (valor_registro != 0) {
            *dir_PC = instruccion - 1;
        }
    }
}

// Syscalls que sacan al proceso de EXEC: la CPU debe devolver el control al
// kernel y dejar de pedir instrucciones. MEM_* tambien devuelve control para
// forzar refresh de contexto/tabla de segmentos antes de continuar.
bool instruccion_devuelve_control(char* nombre) {
    return strcmp(nombre, "EXIT") == 0
        || strcmp(nombre, "SLEEP") == 0
        || strcmp(nombre, "STDIN") == 0
    || strcmp(nombre, "STDOUT") == 0
    || strcmp(nombre, "MEM_ALLOC") == 0
    || strcmp(nombre, "MEM_FREE") == 0
    || strcmp(nombre, "MUTEX_LOCK") == 0;
}

// Devuelve true si la CPU debe seguir ejecutando el mismo proceso (pedir la
// siguiente instruccion), false si el proceso devolvio el control al kernel.
bool ejecutar_instruccion(char* nombre, char** parametros) {
    // "FIN"/"ERROR" no son instrucciones: son centinelas que devuelve Kernel Memory
    // cuando se pide un PC fuera del programa o un PID inexistente. La CPU debe
    // finalizar el proceso, no tratarlos como instruccion desconocida (que la haria
    // seguir pidiendo indefinidamente).
    if (strcmp(nombre, "FIN") == 0 || strcmp(nombre, "ERROR") == 0) {
        log_error(logger, "PID: %u - Kernel Memory devolvió '%s'; se finaliza el proceso", pid, nombre);
        enviar_syscall(conexion_kernel_scheduler, pid, "EXIT");
        return false;
    }

    t_instruccion func = dictionary_get(dic_instrucciones, nombre);

    if (func != NULL) {
        // Log obligatorio: instruccion ejecutada con sus parametros.
        char* params_str = string_new();
        for (int i = 0; parametros != NULL && parametros[i] != NULL; i++) {
            if (i > 0) string_append(&params_str, " ");
            string_append(&params_str, parametros[i]);
        }
        log_info(logger, "## PID: %u - Ejecutando: %s - %s", pid, nombre, params_str);
        free(params_str);

        hubo_seg_fault = false;
        func(parametros);

        // SEG_FAULT: el proceso ya se devolvio al KS; se corta sin sumar PC.
        if (hubo_seg_fault) {
            hubo_seg_fault = false;
            return false;
        }

        registros_cpu.PC += 1;
        return !instruccion_devuelve_control(nombre);
    } else {
        log_error(logger, "Instrucción %s no reconocida", nombre);
        return true;
    }
}

void instruccion_NOOP(char** parametros) {
    if (parametros != NULL && parametros[0] != NULL) {
        return;
    }
}

void instruccion_SET(char** parametros) {
    char* registro = parametros[0];
    void* dir_registro = dictionary_get(dic_registros, registro);

    if (registro_32(registro)) {
        uint32_t valor = (uint32_t)atoi(parametros[1]);
        *((uint32_t*) dir_registro) = valor;
    } else {
        uint8_t valor = (uint8_t)atoi(parametros[1]);
        *((uint8_t*) dir_registro) = valor;
    }
}

void instruccion_SUM(char** parametros) {
    char* registro_destino = parametros[0];
    void* dir_registro_destino = dictionary_get(dic_registros, registro_destino);
    char* registro_origen = parametros[1];
    void* dir_registro_origen = dictionary_get(dic_registros, registro_origen);

    if (registro_32(registro_destino)) {
        *((uint32_t*) dir_registro_destino) += *((uint32_t*) dir_registro_origen);
    } else {
        *((uint8_t*) dir_registro_destino) += *((uint8_t*) dir_registro_origen);
    }
}

void instruccion_SUB(char** parametros) {
    char* registro_destino = parametros[0];
    void* dir_registro_destino = dictionary_get(dic_registros, registro_destino);
    char* registro_origen = parametros[1];
    void* dir_registro_origen = dictionary_get(dic_registros, registro_origen);

    if (registro_32(registro_destino)) {
        *((uint32_t*) dir_registro_destino) -= *((uint32_t*) dir_registro_origen);
    } else {
        *((uint8_t*) dir_registro_destino) -= *((uint8_t*) dir_registro_origen);
    }
}

void intruccion_COPY_MEM(char** parametros) {
    if (parametros == NULL || parametros[0] == NULL) {
        printf("COPY_MEM: parametros invalidos\n");
        return;
    }

    char* registro_tamanio = parametros[0];
    void* dir_registro_tamanio = dictionary_get(dic_registros, registro_tamanio);
    void* dir_registro_SI = dictionary_get(dic_registros, "SI");
    void* dir_registro_DI = dictionary_get(dic_registros, "DI");

    if (dir_registro_tamanio == NULL || dir_registro_SI == NULL || dir_registro_DI == NULL) {
        printf("COPY_MEM: registro invalido\n");
        return;
    }

    uint32_t dir_logica_origen = *((uint32_t*) dir_registro_SI);
    uint32_t dir_logica_destino = *((uint32_t*) dir_registro_DI);
    uint32_t dir_fisica_origen = 0;
    uint32_t dir_fisica_destino = 0;
    uint32_t bytes_a_copiar = registro_32(registro_tamanio) ? sizeof(uint32_t) : sizeof(uint8_t);

    if (!traducir_direccion(dir_logica_origen, bytes_a_copiar, &dir_fisica_origen) ||
        !traducir_direccion(dir_logica_destino, bytes_a_copiar, &dir_fisica_destino)) {
        log_error(logger, "COPY_MEM: fallo traduccion de direccion logica");
        notificar_seg_fault();
        return;
    }

    uint8_t buffer_1 = 0;
    uint32_t buffer_4 = 0;
    void* buffer = (bytes_a_copiar == sizeof(uint32_t)) ? (void*) &buffer_4 : (void*) &buffer_1;

    if (!cpu_leer_memoria(dir_fisica_origen, buffer, bytes_a_copiar)) {
        log_error(logger, "COPY_MEM: fallo lectura de memoria en direccion fisica %u", dir_fisica_origen);
        return;
    }

    if (!cpu_escribir_memoria(dir_fisica_destino, buffer, bytes_a_copiar)) {
        log_error(logger, "COPY_MEM: fallo escritura de memoria en direccion fisica %u", dir_fisica_destino);
        return;
    }

    uint32_t valor_copiado = (bytes_a_copiar == sizeof(uint32_t)) ? buffer_4 : buffer_1;
    log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u",
             pid, dir_fisica_origen, valor_copiado);
    log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u",
             pid, dir_fisica_destino, valor_copiado);
}

void instruccion_MOV_IN(char** parametros) {

    if (parametros == NULL || parametros[0] == NULL) {
        log_error(logger, "MOV_IN: parametros invalidos");
        return;
    }

    char* registro = parametros[0];
    void* registro_valor = dictionary_get(dic_registros, registro);
    void* dir_registro_SI = dictionary_get(dic_registros, "SI");

    if (registro_valor == NULL || dir_registro_SI == NULL) {
        log_error(logger, "MOV_IN: registro invalido");
        return;
    }

    uint32_t dir_logica =  *((uint32_t*) dir_registro_SI) ;
    uint32_t dir_fisica = 0;

    uint32_t datos_a_copiar = 0;
    uint32_t tamanio = registro_32(registro) ? sizeof(uint32_t) : sizeof(uint8_t);
    if (!traducir_direccion(dir_logica, tamanio, &dir_fisica)) {
        log_error(logger, "MOV_IN: fallo traduccion de direccion logica %u", dir_logica);
        notificar_seg_fault();
        return;
    }



    if (registro_32(registro)) {
                if (!cpu_leer_memoria(dir_fisica, &datos_a_copiar, sizeof(uint32_t))) {
                    log_error(logger, "MOV_IN: fallo lectura de memoria en direccion fisica %u", dir_fisica);
                    return;
                }
                *((uint32_t*) registro_valor) = (uint32_t)datos_a_copiar;


    } else {
        if (!cpu_leer_memoria(dir_fisica, &datos_a_copiar, sizeof(uint8_t))) {
            log_error(logger, "MOV_IN: fallo lectura de memoria en direccion fisica %u", dir_fisica);
            return;
        }
        *((uint8_t*) registro_valor) = (uint8_t)datos_a_copiar;
    }

    log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u",
             pid, dir_fisica, datos_a_copiar);
}

void instruccion_MOV_OUT(char** parametros) {
    if (parametros == NULL || parametros[0] == NULL) {
        log_error(logger, "MOV_OUT: parametros invalidos");
        return;
    }

    char* registro = parametros[0];
    void* registro_valor = dictionary_get(dic_registros, registro);
    void* dir_registro_DI = dictionary_get(dic_registros, "DI");

    if (registro_valor == NULL || dir_registro_DI == NULL) {
        log_error(logger, "MOV_OUT: registro invalido");
        return;
    }

    uint32_t dir_logica =  *((uint32_t*) dir_registro_DI) ;
    uint32_t dir_fisica = 0;
    uint32_t tamanio = registro_32(registro) ? sizeof(uint32_t) : sizeof(uint8_t);
    if (!traducir_direccion(dir_logica, tamanio, &dir_fisica)) {
        log_error(logger, "MOV_OUT: fallo traduccion de direccion logica %u", dir_logica);
        notificar_seg_fault();
        return;
    }

    if (registro_32(registro)) {
                if (!cpu_escribir_memoria(dir_fisica, (uint32_t*)registro_valor, sizeof(uint32_t))) {
                    log_error(logger, "MOV_OUT: fallo escritura de memoria en direccion fisica %u", dir_fisica);
                    return;
                }


    } else {
        if (!cpu_escribir_memoria(dir_fisica, (uint8_t*)registro_valor, sizeof(uint8_t))) {
            log_error(logger, "MOV_OUT: fallo escritura de memoria en direccion fisica %u", dir_fisica);
            return;
        }
    }

    uint32_t valor_escrito = registro_32(registro) ? *((uint32_t*) registro_valor) : *((uint8_t*) registro_valor);
    log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u",
             pid, dir_fisica, valor_escrito);
}

// Funciones para las syscalls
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
    char* syscall_completa = string_from_format("MEM_ALLOC %s %s", parametros[0], parametros[1]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_EXIT(char** parametros) {
    enviar_syscall(conexion_kernel_scheduler, pid, "EXIT");
}

void instruccion_MUTEX_UNLOCK(char** parametros) {
    char* syscall_completa = string_from_format("MUTEX_UNLOCK %s", parametros[0]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_MEM_FREE(char** parametros) {
    char* syscall_completa = string_from_format("MEM_FREE %s", parametros[0]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_STDOUT(char** parametros) {
    // parametros: [direccion_logica, tamanio]. Se resuelven a valores porque el
    // Kernel los recibe como enteros (atoi), no como nombres de registro.
    uint32_t direccion = resolver_operando(parametros[0]);
    uint32_t tamanio = resolver_operando(parametros[1]);
    char* syscall_completa = string_from_format("STDOUT %u %u", direccion, tamanio);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_STDIN(char** parametros) {
    // parametros: [direccion_logica, tamanio]. Ver nota en instruccion_STDOUT.
    uint32_t direccion = resolver_operando(parametros[0]);
    uint32_t tamanio = resolver_operando(parametros[1]);
    char* syscall_completa = string_from_format("STDIN %u %u", direccion, tamanio);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}

void instruccion_INIT_PROC(char** parametros) {
    char* syscall_completa = string_from_format("INIT_PROC %s %s", parametros[0], parametros[1]);
    enviar_syscall(conexion_kernel_scheduler, pid, syscall_completa);
    free(syscall_completa);
}