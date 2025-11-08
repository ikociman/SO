#ifndef STORAGE_METADATA_H
#define STORAGE_METADATA_H

#include <includes.h>

typedef struct {
    int tamanio;
    int* bloques;
    int bloques_count;
    char* estado;
} t_metadata;


t_metadata* metadata_load(char* path_metadata);
int metadata_write_atomic(char* dir_path, t_metadata* meta);
void metadata_free(t_metadata* meta);
int actualizar_bloque_en_metadata(t_file* file, int nro_bloque_logico, int nuevo_bloque_fisico);
int agregar_bloque_en_metadata(t_file* file, int nuevo_bloque_fisico);
int actualizar_tamanio_en_metadata(t_file* file, int nuevo_tamanio);



#endif // STORAGE_METADATA_H
