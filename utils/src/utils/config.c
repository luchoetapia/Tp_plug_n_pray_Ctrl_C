#include "config.h"

char* copiar_string_config(t_config* config, char* key) {
    char* valor = config_get_string_value(config, key);

    char* copia = malloc(strlen(valor) + 1);
    strcpy(copia, valor);

    return copia;
}
char** obtener_parametros(int argc, char* argv[], int cantidad_parametros, char* mensaje_uso) {
    if (argc < cantidad_parametros + 1) {
        printf("%s\n", mensaje_uso);
        exit(EXIT_FAILURE);
    }

    char** parametros = malloc(sizeof(char*) * cantidad_parametros);

    for (int i = 0; i < cantidad_parametros; i++) {
        char* origen = argv[i + 1];
        int largo = strlen(origen) + 1; 

        parametros[i] = malloc(largo);

        memccpy(parametros[i], origen, '\0', largo);
    }

    return parametros;
}