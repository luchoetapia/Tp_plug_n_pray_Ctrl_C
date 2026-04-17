#include "config.h"

char* copiar_string_config(t_config* config, char* key) {
    char* valor = config_get_string_value(config, key);

    char* copia = malloc(strlen(valor) + 1);
    strcpy(copia, valor);

    return copia;
}