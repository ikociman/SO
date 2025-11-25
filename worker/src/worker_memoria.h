#ifndef MEMORIA_WORKER_H
#define MEMORIA_WORKER_H

#include "includes.h"
#include "worker.h"
#include <time.h>

// Inicialización y destrucción del sistema de memoria
bool inicializar_memoria(void);
void destruir_memoria(void);

// Operaciones de lectura y escritura
bool leer_memoria(int query_id, char* file_name, char* tag_name, int direccion_base, void* buffer_destino, int tamanio);
bool escribir_memoria(int query_id, char* file_name, char* tag_name, int direccion_base, void* buffer_origen, int tamanio);

// Operaciones de persistencia
bool flush_file_tag(int query_id, char* file_name, char* tag_name);
bool flush_todas_las_paginas_modificadas(int query_id);

// Carga de páginas
int cargar_pagina(int query_id, char* file_name, char* tag_name, int numero_pagina);

char* solicitar_bloque_a_storage(int query_id, char* file_name, char* tag_name, int numero_pagina);

#endif // MEMORIA_WORKER_H