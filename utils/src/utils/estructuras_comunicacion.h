#ifndef ESTRUCTURAS_COMUNICACION_H
#define ESTRUCTURAS_COMUNICACION_H

typedef struct {
    char* path_query;
    int prioridad;
} t_query_handshake;

typedef struct {
    char* id;
} t_worker_handshake;

#endif