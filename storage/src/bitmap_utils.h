#ifndef BITMAP_UTILS_H
#define BITMAP_UTILS_H

#include "includes.h"

int link_logical_to_physical(const char* physical_path, const char* logical_path);
//VERIFICACION DE EXISTENCIA DE FILE:TAG si existe devuelve 0, sino -1
int verificar_existencia_file_tag(t_file* file);
//Devuelve el path completo del file:tag
char* obtener_path_file(t_file* file);
t_config* obtener_metadata_congfig(char* path_file_tag);

#endif