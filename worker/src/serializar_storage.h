#ifndef SERIALIZAR_STORAGE_H
#define SERIALIZAR_STORAGE_H

#include "includes.h"

// Funciones para serializar operaciones hacia Storage
t_buffer* serializar_crear_file(int query_id, char* nombre_file, char* tag);
t_buffer* serializar_truncar_file(int query_id, char* nombre_file, char* tag, int tamanio);
t_buffer* serializar_write_bloque(int query_id, char* nombre_file, char* tag, int nro_bloque, void* contenido, int tam_contenido);
t_buffer* serializar_read_bloque(int query_id, char* nombre_file, char* tag, int nro_bloque);
t_buffer* serializar_tag_file(int query_id, char* file_origen, char* tag_origen, char* file_destino, char* tag_destino);
t_buffer* serializar_commit_tag(int query_id, char* nombre_file, char* tag);
t_buffer* serializar_delete_tag(int query_id, char* nombre_file, char* tag);

// Funciones para deserializar respuestas de Storage
char* deserializar_lectura_bloque(t_buffer* buffer);

#endif // SERIALIZAR_STORAGE_H
