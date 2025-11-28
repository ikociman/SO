#ifndef BITMAP_UTILS_H
#define BITMAP_UTILS_H

#include "includes.h"

typedef enum {
    FILE_NO_EXISTE = -2,
    TAG_NO_EXISTE = -1,
    FILE_Y_TAG_EXISTEN = 0
} verificacion_t;

int link_logical_to_physical(const char* physical_path, const char* logical_path);
int fs_find_first_free(void);
int fs_alloc_block(void);
int fs_free_block(int idx); 
int unlink_logical_to_physical(const char* physical_path, const char* logical_path);
int relink_logical_atomic(const char* logical_path, const char* new_physical_path);

//VERIFICACION DE EXISTENCIA DE FILE:TAG si existe devuelve 0, sino -1
verificacion_t verificar_existencia_file_tag(t_file* file);

int verificar_limite_tamanio_file(t_file* file, int base, int tamanio);
int verificar_estado_file_tag(t_file* file);

//Devuelve el path completo del file:tag
char* obtener_path_file(t_file* file);
t_config* obtener_metadata_congfig(char* path_file_tag);
char* obtener_bloque_logico(t_file* file, int base);
int obtener_bloque_fisico(t_file* file, int nro_bloque_logico);

int calcular_numero_hardlink(char* path_file_tag);
int escribir_en_bloque(const char* contenido, const char* path_logico, int offset);
char* leer_de_bloque(const char* path_logico, int offset, int length);
void enviar_contenido(int fd, char* contenido);

#endif