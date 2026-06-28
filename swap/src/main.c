#include "main.h"

int main(int argc, char* argv[]) {
    char* path_config = (argc > 1) ? argv[1] : "./swap.config";

    iniciar_config(path_config);
    iniciar_logger();

    char* swap_file_path = get_config("SWAP_FILE_PATH");
    uint32_t swap_file_size_cfg = (uint32_t) get_config_int("SWAP_FILE_SIZE");
    uint32_t block_size_cfg = (uint32_t) get_config_int("BLOCK_SIZE");
    char* ip_kernel_memory = get_config("IP_KERNELMEMORY");
    char* puerto_kernel_memory = get_config("PUERTO_KERNELMEMORY");

    if (!inicializar_archivo_swap(swap_file_path, swap_file_size_cfg, block_size_cfg)) {
        logear_error("No se pudo inicializar el archivo de SWAP");
        finalizar_logger();
        finalizar_config();
        return EXIT_FAILURE;
    }

    int conexion_kernel = conectar_a_kernel_memory(ip_kernel_memory, puerto_kernel_memory);
    if (conexion_kernel == -1) {
        if (archivo_swap != NULL) fclose(archivo_swap);
        finalizar_logger();
        finalizar_config();
        return EXIT_FAILURE;
    }

    atender_kernel_memory(conexion_kernel);

    if (archivo_swap != NULL) fclose(archivo_swap);
    liberar_conexion(conexion_kernel);
    finalizar_logger();
    finalizar_config();

    return EXIT_SUCCESS;
}
