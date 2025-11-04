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

#endif // STORAGE_METADATA_H
