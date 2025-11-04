#include "bitmap_utils.h"

int link_logical_to_physical(const char* physical_path, const char* logical_path) {
    // Crea logical_blocks/000123.dat como hard link a physical_blocks/block0123.dat
    if (link(physical_path, logical_path) == -1) {
        // Manejar EXDEV (distinto FS), EEXIST, ENOENT, EPERM, etc.
        return -1;
    }
    return 0;
}

//VERIFICACION DE EXISTENCIA DE FILE:TAG si existe devuelve 0, sino -1
int verificar_existencia_file_tag(t_file* file){
    char* path = obtener_path_file(file);
    int existe = access(path, F_OK) != -1;
    free(path);
    return existe;
}

//Devuelve el path completo del file:tag
char* obtener_path_file(t_file* file){
    int tamanio = snprintf(NULL, 0, "%s/files/%s/%s", config->punto_montaje, file->nombre_file, file->tag);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/%s/%s", config->punto_montaje, file->nombre_file, file->tag);

    return result;
}

t_config* obtener_metadata_congfig(char* path_file_tag){
    char* metadata_path = malloc(strlen(path_file_tag) + strlen("/metadata.config") + 1);
    sprintf(metadata_path, "%s/metadata.config", path_file_tag);
    t_config* metadata_config = config_create(metadata_path);
    if (metadata_config == NULL) {
        free(metadata_path);
        detener_ejecucion("No se pudo cargar el archivo de configuración metadata.config.");
    }
    free(metadata_path);
    return metadata_config;

}