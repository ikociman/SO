#ifndef TABLAS_PAGINAS_H
#define TABLAS_PAGINAS_H

#include <utils/utiles.h>
#include "config.h"

// #include "variables_globales.h"
#include "worker.h"
//#include "deserializar.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

#include <string.h>


// Identificador único para File:Tag
typedef struct {
    char* nombre_file;
    char* nombre_tag;
} t_file_tag;

// Entrada individual de la tabla de páginas
typedef struct {
    int numero_pagina;      // Número de página (logico)
    int numero_marco;       // Marco físico 
    bool presente;          // Bit de presencia //TODO: CLOCK
    bool modificado;        // Bit de modificación //TODO:CLOCK
    bool referenciado;      // Bit de referencia //TODO:CLOCK
} t_entrada_pagina;

// Tabla de páginas completa para un File:Tag
typedef struct {
    t_file_tag* file_tag;
    t_list* entradas;    
} t_tabla_paginas;

// Gestor global de todas las tablas
typedef struct {
    t_dictionary* tablas;   // Key: "nombre_file:nombre_tag", Value: t_tabla_paginas*
} t_gestor_tablas;


// Crear identificador File:Tag
t_file_tag* file_tag_crear(const char*  nombre_file, const char*  nombre_tag);

// Destruir identificador File:Tag
void file_tag_destruir(t_file_tag* ft);

// Convertir File:Tag a string "nombre_file:nombre_tag"
char* file_tag_a_string(t_file_tag* ft);



// Iniciar todo
t_gestor_tablas* gestor_tablas_crear(void);

// Destruir todo
void gestor_tablas_destruir(t_gestor_tablas* gestor);

// Crear una nueva tabla para un FILE:TAG
t_tabla_paginas* tabla_paginas_crear(t_file_tag* ft);

// Destruir una sola tabla
void tabla_paginas_destruir(t_tabla_paginas* tabla);

// Obtener tabla de páginas (crea una nueva si no existe)
t_tabla_paginas* obtener_tabla_paginas(t_gestor_tablas* gestor, t_file_tag* ft);

// Agregar una entrada de página a la tabla
void tabla_agregar_entrada(t_tabla_paginas* tabla, int numero_pagina);

// Buscar una entrada específica en la tabla
t_entrada_pagina* tabla_buscar_entrada(t_tabla_paginas* tabla, int numero_pagina);

// Marcar página como presente en memoria
void tabla_marcar_presente(t_tabla_paginas* tabla, int numero_pagina, int marco);

// Marcar página como modificada
void tabla_marcar_modificada(t_tabla_paginas* tabla, int numero_pagina);

// Invalidar página (sacarla de memoria)
void tabla_invalidar_pagina(t_tabla_paginas* tabla, int numero_pagina);

// Eliminar tabla de un File:Tag específico
void gestor_eliminar_tabla(t_gestor_tablas* gestor, t_file_tag* ft);

void bajar_a_storage(t_entrada_pagina* pagina, int numero_pagina); //TODO

#endif 







