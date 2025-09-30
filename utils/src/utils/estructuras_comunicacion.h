#ifndef ESTRUCTURAS_COMUNICACION_H
#define ESTRUCTURAS_COMUNICACION_H

typedef struct {
    char* path_query;
    int prioridad;
} t_query_handshake;

typedef struct {
    char* id;
} t_worker_handshake;

typedef struct {
    int query_id;
    char* nombre_file;
    char* tag;
} t_file;

typedef struct {
    t_file* file;
    int tamanio;
} t_truncar_file;

typedef struct {
    t_file* file_origen;
    t_file* file_nuevo;
} t_tag_file;

typedef struct {
    t_file* file;
    int base;
    char* contenido;
} t_write_bloque;

typedef struct {
    t_file* file;
    int base;
    int tamanio;
} t_read_bloque;

#endif