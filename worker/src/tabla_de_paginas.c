#include "tabla_de_paginas.h"
#include <commons/log.h>

extern t_log* logger; 

t_file_tag* file_tag_crear(const char* nombre_file, const char* nombre_tag) {
    t_file_tag* ft = malloc(sizeof(t_file_tag));
    ft->nombre_file = strdup(nombre_file);
    ft->nombre_tag = strdup(nombre_tag);
    return ft;
}

void file_tag_destruir(t_file_tag* ft) {
    if (ft) {
        free(ft->nombre_file);
        free(ft->nombre_tag);
        free(ft);
    }
}

char* file_tag_a_string(t_file_tag* ft) {
    char* resultado = malloc(512);  
    snprintf(resultado, 512, "%s:%s", ft->nombre_file, ft->nombre_tag);
    return resultado;
}


t_gestor_tablas* gestor_tablas_crear(void) {
    t_gestor_tablas* gestor = malloc(sizeof(t_gestor_tablas));
    gestor->tablas = dictionary_create();
    //log_info(logger, "Gestor de tablas de páginas inicializado");
    return gestor;
}

void gestor_tablas_destruir(t_gestor_tablas* gestor) {
    if (gestor) {
        dictionary_destroy_and_destroy_elements(gestor->tablas, 
                                                 (void*)tabla_paginas_destruir);
        free(gestor);
        //log_info(logger, "Gestor de tablas de páginas destruido");
    }
}


t_tabla_paginas* tabla_paginas_crear(t_file_tag* ft) {
    t_tabla_paginas* tabla = malloc(sizeof(t_tabla_paginas));
    tabla->file_tag = ft;
    tabla->entradas = list_create();
    
    //log_debug(logger, "Tabla de páginas creada para %s:%s", 
             // ft->nombre_file, ft->nombre_tag);
    
    return tabla;
}

void tabla_paginas_destruir(t_tabla_paginas* tabla) {
    if (tabla) {
        file_tag_destruir(tabla->file_tag);
        list_destroy_and_destroy_elements(tabla->entradas, free);
        free(tabla);
    }
}

t_tabla_paginas* obtener_tabla_paginas(t_gestor_tablas* gestor, t_file_tag* ft) {
    char* key = file_tag_a_string(ft);
    t_tabla_paginas* tabla = dictionary_get(gestor->tablas, key);
    printf("llegue");
    // Si no existe, crear una nueva
    if (!tabla) {
        // Crear copia del file_tag para la tabla
        t_file_tag* ft_copia = file_tag_crear(ft->nombre_file, ft->nombre_tag);
        tabla = tabla_paginas_crear(ft_copia);
        dictionary_put(gestor->tablas, key, tabla);
        
        //log_info(logger, "Nueva tabla de páginas creada para %s", key);
    }
    
    free(key);
    return tabla;
}

void tabla_agregar_entrada(t_tabla_paginas* tabla, int numero_pagina) {
    // Verificar que no exista ya
    t_entrada_pagina* entrada_existente = tabla_buscar_entrada(tabla, numero_pagina);
    if (entrada_existente) {
        /*log_warning(logger, "La página %d ya existe en la tabla de %s:%s", 
                    numero_pagina, tabla->file_tag->nombre_file, 
                    tabla->file_tag->nombre_tag);*/
        return;
    }
    
    // Crear nueva entrada
    t_entrada_pagina* entrada = malloc(sizeof(t_entrada_pagina));
    entrada->numero_pagina = numero_pagina;
    entrada->numero_marco = -1;
    entrada->presente = false;
    entrada->modificado = false;
    entrada->referenciado = false;
    
    list_add(tabla->entradas, entrada);
    
    //log_debug(logger, "Entrada agregada: Página %d en tabla de %s:%s", 
              //numero_pagina, tabla->file_tag->nombre_file, 
             // tabla->file_tag->nombre_tag);
}

t_entrada_pagina* tabla_buscar_entrada(t_tabla_paginas* tabla, int numero_pagina) {
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_pagina* entrada = list_get(tabla->entradas, i);
        if (entrada->numero_pagina == numero_pagina) {
            return entrada;
        }
    }
    return NULL;
}

void tabla_marcar_presente(t_tabla_paginas* tabla, int numero_pagina, int marco) {
    t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
    
    if (!entrada) {
        // Si no existe, crearla primero
        tabla_agregar_entrada(tabla, numero_pagina);
        entrada = tabla_buscar_entrada(tabla, numero_pagina);
    }
    
    entrada->presente = true;
    entrada->numero_marco = marco;
    entrada->referenciado = true;
    
   // log_debug(logger, "Página %d marcada presente en marco %d (%s:%s)", 
       //       numero_pagina, marco, 
         //     tabla->file_tag->nombre_file, tabla->file_tag->nombre_tag);
}

void tabla_marcar_modificada(t_tabla_paginas* tabla, int numero_pagina) {
    t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
    
    if (entrada && entrada->presente) {
        entrada->modificado = true;
        //log_debug(logger, "Página %d marcada como modificada (%s:%s)", 
           //       numero_pagina, 
             //     tabla->file_tag->nombre_file, tabla->file_tag->nombre_tag);
    }
}

void tabla_invalidar_pagina(t_tabla_paginas* tabla, int numero_pagina) {
    t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
    
    if (entrada) {
        entrada->presente = false;
        entrada->numero_marco = -1;
        entrada->modificado = false;
        
        //log_debug(logger, "Página %d invalidada (%s:%s)", 
               //   numero_pagina, 
                 // tabla->file_tag->nombre_file, tabla->file_tag->nombre_tag);
    }
}

void gestor_eliminar_tabla(t_gestor_tablas* gestor, t_file_tag* ft) {
    char* key = file_tag_a_string(ft);
    t_tabla_paginas* tabla = dictionary_remove(gestor->tablas, key);
    
    if (tabla) {
        //log_info(logger, "Tabla de páginas eliminada para %s", key);
        tabla_paginas_destruir(tabla);
    }
    
    free(key);
}
