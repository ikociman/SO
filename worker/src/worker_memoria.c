#include "worker_memoria.h"
#include "tabla_de_paginas.h"
#include "serializar_storage.h"
#include "query_interpreter.h"
#include <string.h>
#include <stdlib.h>

// Variables globales del sistema de memoria
void* memoria_fisica = NULL;
t_gestor_tablas* gestor_tablas = NULL;
t_list* marcos_libres = NULL;
t_list* marcos_ocupados = NULL;
int cantidad_marcos = 0;
t_list* lista_lru = NULL;  // Para LRU
int puntero_clock = 0;      // Para CLOCK-M
pthread_mutex_t mutex_memoria = PTHREAD_MUTEX_INITIALIZER;

// Estructura para mantener información de marcos
typedef struct {
    int numero_marco;
    t_file_tag* file_tag;
    int numero_pagina;
    bool modificado;
    bool referenciado;
    time_t ultimo_acceso;  // Para LRU
} t_info_marco;

bool inicializar_memoria() {
    if (!config || tam_bloque <= 0) {
        log_error(logger, "Configuración no válida para inicializar memoria");
        return false;
    }
    
    // Calcular cantidad de marcos
    cantidad_marcos = config->tam_memoria / tam_bloque;
    
    // Asignar memoria física
    memoria_fisica = malloc(config->tam_memoria);
    if (!memoria_fisica) {
        log_error(logger, "No se pudo asignar memoria física de %d bytes", config->tam_memoria);
        return false;
    }
    memset(memoria_fisica, 0, config->tam_memoria);
    
    // Inicializar gestor de tablas de páginas
    gestor_tablas = gestor_tablas_crear();
    
    // Inicializar listas de marcos
    marcos_libres = list_create();
    marcos_ocupados = list_create();
    
    // Inicializar todos los marcos como libres
    for (int i = 0; i < cantidad_marcos; i++) {
        t_info_marco* info = malloc(sizeof(t_info_marco));
        info->numero_marco = i;
        info->file_tag = NULL;
        info->numero_pagina = -1;
        info->modificado = false;
        info->referenciado = false;
        info->ultimo_acceso = 0;
        list_add(marcos_libres, info);
    }
    
    // Inicializar estructuras específicas del algoritmo
    if (strcmp(config->algoritmo_reemplazo, "LRU") == 0) {
        lista_lru = list_create();
    }
    
    log_info(logger, "Memoria inicializada: %d bytes, %d marcos de %d bytes", 
             config->tam_memoria, cantidad_marcos, tam_bloque);
    
    return true;
}

void destruir_memoria() {
    pthread_mutex_lock(&mutex_memoria);
    
    if (memoria_fisica) {
        free(memoria_fisica);
        memoria_fisica = NULL;
    }
    
    if (gestor_tablas) {
        gestor_tablas_destruir(gestor_tablas);
        gestor_tablas = NULL;
    }
    
    if (marcos_libres) {
        list_destroy_and_destroy_elements(marcos_libres, free);
        marcos_libres = NULL;
    }
    
    if (marcos_ocupados) {
        list_destroy_and_destroy_elements(marcos_ocupados, free);
        marcos_ocupados = NULL;
    }
    
    if (lista_lru) {
        list_destroy(lista_lru);
        lista_lru = NULL;
    }
    
    pthread_mutex_unlock(&mutex_memoria);
}

int obtener_marco_libre() {
    if (list_is_empty(marcos_libres)) {
        return -1;
    }
    
    t_info_marco* marco = list_remove(marcos_libres, 0);
    list_add(marcos_ocupados, marco);
    
    return marco->numero_marco;
}

t_info_marco* buscar_info_marco(int numero_marco) {
    for (int i = 0; i < list_size(marcos_ocupados); i++) {
        t_info_marco* info = list_get(marcos_ocupados, i);
        if (info->numero_marco == numero_marco) {
            return info;
        }
    }
    return NULL;
}

void liberar_marco(int numero_marco) {
    t_info_marco* info = NULL;
    
    // Buscar y remover de marcos ocupados
    for (int i = 0; i < list_size(marcos_ocupados); i++) {
        t_info_marco* marco = list_get(marcos_ocupados, i);
        if (marco->numero_marco == numero_marco) {
            info = list_remove(marcos_ocupados, i);
            break;
        }
    }
    
    if (info) {
        // Limpiar información del marco
        info->file_tag = NULL;
        info->numero_pagina = -1;
        info->modificado = false;
        info->referenciado = false;
        info->ultimo_acceso = 0;
        
        // Agregar a marcos libres
        list_add(marcos_libres, info);
        
        // Si usa LRU, remover de lista LRU
        if (lista_lru) {
            for (int i = 0; i < list_size(lista_lru); i++) {
                t_info_marco* marco_lru = list_get(lista_lru, i);
                if (marco_lru->numero_marco == numero_marco) {
                    list_remove(lista_lru, i);
                    break;
                }
            }
        }
    }
}

int algoritmo_lru() {
    if (list_is_empty(lista_lru)) {
        return -1;
    }
    
    // El primero de la lista es el menos recientemente usado
    t_info_marco* victima = list_get(lista_lru, 0);
    return victima->numero_marco;
}

int algoritmo_clock_m() {
    int intentos = 0;
    int max_intentos = cantidad_marcos * 2;
    
    while (intentos < max_intentos) {
        for (int i = 0; i < list_size(marcos_ocupados); i++) {
            int indice = (puntero_clock + i) % list_size(marcos_ocupados);
            t_info_marco* marco = list_get(marcos_ocupados, indice);
            
            // Primera pasada: buscar (0,0)
            if (!marco->referenciado && !marco->modificado) {
                puntero_clock = (indice + 1) % list_size(marcos_ocupados);
                return marco->numero_marco;
            }
        }
        
        for (int i = 0; i < list_size(marcos_ocupados); i++) {
            int indice = (puntero_clock + i) % list_size(marcos_ocupados);
            t_info_marco* marco = list_get(marcos_ocupados, indice);
            
            // Segunda pasada: buscar (0,1) y poner R=0
            if (!marco->referenciado && marco->modificado) {
                puntero_clock = (indice + 1) % list_size(marcos_ocupados);
                return marco->numero_marco;
            }
            marco->referenciado = false;
        }
        
        intentos++;
    }
    
    // Si llegamos aquí, elegir el primero
    if (!list_is_empty(marcos_ocupados)) {
        t_info_marco* marco = list_get(marcos_ocupados, puntero_clock);
        puntero_clock = (puntero_clock + 1) % list_size(marcos_ocupados);
        return marco->numero_marco;
    }
    
    return -1;
}

int seleccionar_victima() {
    int marco_victima = -1;
    
    if (strcmp(config->algoritmo_reemplazo, "LRU") == 0) {
        marco_victima = algoritmo_lru();
    } else if (strcmp(config->algoritmo_reemplazo, "CLOCK-M") == 0) {
        marco_victima = algoritmo_clock_m();
    }
    
    return marco_victima;
}

bool escribir_bloque_a_storage(int query_id, char* file_name, char* tag_name, int numero_bloque, void* contenido) {
    t_buffer* buffer = serializar_write_bloque(query_id, file_name, tag_name, numero_bloque, contenido, tam_bloque);
    
    crear_y_enviar_paquete(fd_storage, ESCRITURA_BLOQUE, buffer, logger);
    
    t_opcode respuesta = recibir_opcode(fd_storage);
    return respuesta == OK;
}

void* leer_bloque_de_storage(int query_id, char* file_name, char* tag_name, int numero_bloque) {
    // Serializar solicitud
    t_buffer* buffer = serializar_read_bloque(query_id, file_name, tag_name, numero_bloque);
    crear_y_enviar_paquete(fd_storage, LECTURA_BLOQUE, buffer, logger);
    //buffer_destroy(buffer); 
    
    // Esperar respuesta
    t_opcode respuesta = recibir_opcode(fd_storage);
    if(respuesta==QUERY_FINALIZADA_ERROR){
        t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
        t_motivo_finalizacion motivo =buffer_read_motivo(buffer);
        log_debug(logger, "Motivo recibido de Storage: %s", motivo_to_string(motivo));
        // enviar_error(fd_storage, motivo);
        log_error(logger, "Query %d: Error al leer bloque %d de %s:%s - Motivo: %s", 
                 query_id, numero_bloque, file_name, tag_name, motivo_to_string(motivo));
        notificar_error_a_master(query_id, motivo);
        buffer_destroy(buffer);

        return NULL;
    }
    else if (respuesta != LECTURA_BLOQUE) { 
            log_error(logger, "Error al leer bloque de storage. Esperado: %d, Recibido: %d", 
                    LECTURA_BLOQUE, respuesta);
            
            return NULL;
        }
    

    // Recibir el contenido del bloque
    t_buffer* buffer_respuesta = recibir_buffer(fd_storage, logger, true);
    
    if (buffer_respuesta->stream == (void*)-1) {
        log_error(logger, "Error al recibir buffer de Storage");
        buffer_destroy(buffer_respuesta);
        return NULL;
    }
    
    uint32_t contenido_len;
    char* contenido_temp = buffer_read_string(buffer_respuesta, &contenido_len);
    
    buffer_destroy(buffer_respuesta);
    
    // Ajustar al tamaño exacto del bloque
    void* contenido = calloc(tam_bloque, 1); //  Inicializar con ceros
    
    if (contenido_temp) {
        // Copiar solo hasta tam_bloque (por si Storage envía más o menos)
        int bytes_a_copiar = (contenido_len - 1 < tam_bloque) ? (contenido_len - 1) : tam_bloque;
        memcpy(contenido, contenido_temp, bytes_a_copiar);
        free(contenido_temp);
    }
    
    log_debug(logger, "Bloque %d leído correctamente de Storage (%d bytes)", 
              numero_bloque, tam_bloque);
    
    return contenido;
}

int cargar_pagina(int query_id, char* file_name, char* tag_name, int numero_pagina) {
    pthread_mutex_lock(&mutex_memoria);
    
    t_file_tag* ft = file_tag_crear(file_name, tag_name);
    t_tabla_paginas* tabla = obtener_tabla_paginas(gestor_tablas, ft);
    
    // Verificar si la página ya está en memoria
    t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
    if (entrada && entrada->presente) {
        pthread_mutex_unlock(&mutex_memoria);
        file_tag_destruir(ft);
        return entrada->numero_marco;
    }
    
    // Obtener un marco libre o seleccionar víctima
    int marco = obtener_marco_libre();
    
    if (marco == -1) {
        // No hay marcos libres, necesitamos reemplazar
        marco = seleccionar_victima();
        
        if (marco == -1) {
            pthread_mutex_unlock(&mutex_memoria);
            file_tag_destruir(ft);
            return -1;
        }
        
        // Obtener información del marco víctima
        t_info_marco* info_victima = buscar_info_marco(marco);
        
        if (info_victima && info_victima->file_tag) {
            // Log de reemplazo
            log_info(logger, "## Query %d: Se reemplaza la página %s:%s/%d por la %s:%s/%d",
                    query_id, 
                    info_victima->file_tag->nombre_file,
                    info_victima->file_tag->nombre_tag,
                    info_victima->numero_pagina,
                    file_name, tag_name, numero_pagina);
            
            // Si la página víctima está modificada, escribirla a storage
            if (info_victima->modificado) {
                void* direccion = memoria_fisica + (marco * tam_bloque);
                escribir_bloque_a_storage(query_id, 
                                        info_victima->file_tag->nombre_file,
                                        info_victima->file_tag->nombre_tag,
                                        info_victima->numero_pagina,
                                        direccion);
            }
            
            // Invalidar la entrada de la víctima en su tabla
            t_tabla_paginas* tabla_victima = obtener_tabla_paginas(gestor_tablas, info_victima->file_tag);
            tabla_invalidar_pagina(tabla_victima, info_victima->numero_pagina);
            
            log_info(logger, "Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s",
                    query_id, marco, info_victima->file_tag->nombre_file, info_victima->file_tag->nombre_tag);
        }
    }
    
    // Leer la página desde storage
    log_info(logger, "Query %d: - Memoria Miss - File: %s - Tag: %s - Pagina: %d",
            query_id, file_name, tag_name, numero_pagina);
    
    void* contenido = leer_bloque_de_storage(query_id, file_name, tag_name, numero_pagina);
    printf("Contenido leído de storage para %s:%s/%d\n", file_name, tag_name, numero_pagina);
    
    if (!contenido) {
        pthread_mutex_unlock(&mutex_memoria);
        file_tag_destruir(ft);
        return -1;
    }
    
    // Copiar contenido a memoria física
    void* direccion = memoria_fisica + (marco * tam_bloque);
    memcpy(direccion, contenido, tam_bloque);
    free(contenido);
    
    // Actualizar información del marco
    t_info_marco* info_marco = buscar_info_marco(marco);
    if (!info_marco) {
        // Si el marco está libre, buscar en la lista de libres
        for (int i = 0; i < list_size(marcos_libres); i++) {
            t_info_marco* info = list_get(marcos_libres, i);
            if (info->numero_marco == marco) {
                info_marco = list_remove(marcos_libres, i);
                list_add(marcos_ocupados, info_marco);
                break;
            }
        }
    }
    
    if (info_marco) {
        info_marco->file_tag = ft;
        info_marco->numero_pagina = numero_pagina;
        info_marco->modificado = false;
        info_marco->referenciado = true;
        info_marco->ultimo_acceso = time(NULL);
        
        // Para LRU, actualizar la lista
        if (lista_lru) {
            // Remover si ya existe
            for (int i = 0; i < list_size(lista_lru); i++) {
                t_info_marco* m = list_get(lista_lru, i);
                if (m->numero_marco == marco) {
                    list_remove(lista_lru, i);
                    break;
                }
            }
            // Agregar al final (más reciente)
            list_add(lista_lru, info_marco);
        }
    }
    
    // Actualizar tabla de páginas
    tabla_marcar_presente(tabla, numero_pagina, marco);
    
    log_info(logger, "Query %d: Se asigna el Marco: %d a la Página: %d perteneciente al - File: %s - Tag: %s",
            query_id, marco, numero_pagina, file_name, tag_name);
    
    log_info(logger, "Query %d: - Memoria Add - File: %s - Tag: %s - Pagina: %d - Marco: %d",
            query_id, file_name, tag_name, numero_pagina, marco);
    
    pthread_mutex_unlock(&mutex_memoria);
    
    return marco;
}

void actualizar_lru(int numero_marco) {
    if (!lista_lru) return;
    
    // Buscar el marco en la lista LRU
    for (int i = 0; i < list_size(lista_lru); i++) {
        t_info_marco* marco = list_get(lista_lru, i);
        if (marco->numero_marco == numero_marco) {
            // Remover de su posición actual
            list_remove(lista_lru, i);
            // Agregar al final (más reciente)
            list_add(lista_lru, marco);
            marco->ultimo_acceso = time(NULL);
            break;
        }
    }
}

bool leer_memoria(int query_id, char* file_name, char* tag_name, int direccion_base, void* buffer_destino, int tamanio) {
    pthread_mutex_lock(&mutex_memoria);
    
    int bytes_leidos = 0;
    
    while (bytes_leidos < tamanio) {
        int numero_pagina = (direccion_base + bytes_leidos) / tam_bloque;
        int offset_pagina = (direccion_base + bytes_leidos) % tam_bloque;
        int bytes_a_leer = tam_bloque - offset_pagina;
        
        if (bytes_a_leer > (tamanio - bytes_leidos)) {
            bytes_a_leer = tamanio - bytes_leidos;
        }
        
        
        t_file_tag* ft = file_tag_crear(file_name, tag_name);
        t_tabla_paginas* tabla = obtener_tabla_paginas(gestor_tablas, ft);
        t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
        
        int marco;
        if (!entrada || !entrada->presente) {
            
            pthread_mutex_unlock(&mutex_memoria);
            marco = cargar_pagina(query_id, file_name, tag_name, numero_pagina);
            pthread_mutex_lock(&mutex_memoria);
            
            if (marco == -1) {
                file_tag_destruir(ft);
                pthread_mutex_unlock(&mutex_memoria);
                return false;
            }
        } else {
            marco = entrada->numero_marco;
        }
        
        
        usleep(config->retardo_memoria * 1000);
        
        // Leer de memoria física
        void* direccion_fisica = memoria_fisica + (marco * tam_bloque) + offset_pagina;
        memcpy(buffer_destino + bytes_leidos, direccion_fisica, bytes_a_leer);
        
        
        char valor_str[bytes_a_leer + 1];
        memcpy(valor_str, direccion_fisica, bytes_a_leer);
        valor_str[bytes_a_leer] = '\0';
        log_info(logger, "Query %d: Acción: LEER - Dirección Física: %d - Valor: %s",
                query_id, (marco * tam_bloque) + offset_pagina, valor_str);
        
        
        if (entrada) {
            entrada->referenciado = true;
        }
        
        
        t_info_marco* info_marco = buscar_info_marco(marco);
        if (info_marco) {
            info_marco->referenciado = true;
            actualizar_lru(marco);
        }
        
        file_tag_destruir(ft);
        bytes_leidos += bytes_a_leer;
    }
    
    pthread_mutex_unlock(&mutex_memoria);
    return true;
}

bool escribir_memoria(int query_id, char* file_name, char* tag_name, int direccion_base, void* buffer_origen, int tamanio) {
    pthread_mutex_lock(&mutex_memoria);
    
    int bytes_escritos = 0;
    
    while (bytes_escritos < tamanio) {
        int numero_pagina = (direccion_base + bytes_escritos) / tam_bloque;
        int offset_pagina = (direccion_base + bytes_escritos) % tam_bloque;
        int bytes_a_escribir = tam_bloque - offset_pagina;
        
        if (bytes_a_escribir > (tamanio - bytes_escritos)) {
            bytes_a_escribir = tamanio - bytes_escritos;
        }
        
        // Buscar la página en la tabla
        t_file_tag* ft = file_tag_crear(file_name, tag_name);
        t_tabla_paginas* tabla = obtener_tabla_paginas(gestor_tablas, ft);
        t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, numero_pagina);
        
        int marco;
        if (!entrada || !entrada->presente) {
            // Page fault - cargar la página
            pthread_mutex_unlock(&mutex_memoria);
            marco = cargar_pagina(query_id, file_name, tag_name, numero_pagina);
            pthread_mutex_lock(&mutex_memoria);
            
            if (marco == -1) {
                file_tag_destruir(ft);
                pthread_mutex_unlock(&mutex_memoria);
                return false;
            }
            
            // Buscar la entrada nuevamente después de cargar
            entrada = tabla_buscar_entrada(tabla, numero_pagina);
        } else {
            marco = entrada->numero_marco;
        }
        
        // Aplicar retardo de memoria
        usleep(config->retardo_memoria * 1000);
        
        // Escribir en memoria física
        void* direccion_fisica = memoria_fisica + (marco * tam_bloque) + offset_pagina;
        memcpy(direccion_fisica, buffer_origen + bytes_escritos, bytes_a_escribir);
        
        // Log de escritura
        char valor_str[bytes_a_escribir + 1];
        memcpy(valor_str, buffer_origen + bytes_escritos, bytes_a_escribir);
        valor_str[bytes_a_escribir] = '\0';
        log_info(logger, "Query %d: Acción: ESCRIBIR - Dirección Física: %d - Valor: %s",
                query_id, (marco * tam_bloque) + offset_pagina, valor_str);
        
        // Marcar página como modificada
        if (entrada) {
            entrada->modificado = true;
            entrada->referenciado = true;
        }
        tabla_marcar_modificada(tabla, numero_pagina);
        
        // Actualizar información del marco
        t_info_marco* info_marco = buscar_info_marco(marco);
        if (info_marco) {
            info_marco->modificado = true;
            info_marco->referenciado = true;
            actualizar_lru(marco);
        }
        
        file_tag_destruir(ft);
        bytes_escritos += bytes_a_escribir;
    }
    
    pthread_mutex_unlock(&mutex_memoria);
    return true;
}

bool flush_file_tag(int query_id, char* file_name, char* tag_name) {
    pthread_mutex_lock(&mutex_memoria);
    
    t_file_tag* ft = file_tag_crear(file_name, tag_name);
    t_tabla_paginas* tabla = obtener_tabla_paginas(gestor_tablas, ft);
    
    if (!tabla) {
        file_tag_destruir(ft);
        pthread_mutex_unlock(&mutex_memoria);
        return true; // No hay páginas en memoria, nada que hacer
    }
    
    // Recorrer todas las páginas de la tabla
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_pagina* entrada = list_get(tabla->entradas, i);
        
        if (entrada->presente && entrada->modificado) {
            // Buscar información del marco
            t_info_marco* info_marco = buscar_info_marco(entrada->numero_marco);
            
            if (info_marco) {
                // Escribir página a storage
                void* direccion = memoria_fisica + (entrada->numero_marco * tam_bloque);
                bool resultado = escribir_bloque_a_storage(query_id, file_name, tag_name, 
                                                          entrada->numero_pagina, direccion);
                
                if (resultado) {
                    // Limpiar bit de modificado
                    entrada->modificado = false;
                    info_marco->modificado = false;
                } else {
                    log_error(logger, "Error al hacer flush de página %d de %s:%s", 
                             entrada->numero_pagina, file_name, tag_name);
                    file_tag_destruir(ft);
                    pthread_mutex_unlock(&mutex_memoria);
                    return false;
                }
            }
        }
    }
    
    file_tag_destruir(ft);
    pthread_mutex_unlock(&mutex_memoria);
    return true;
}

bool flush_todas_las_paginas_modificadas(int query_id) {
    pthread_mutex_lock(&mutex_memoria);
    
    // Recorrer todos los marcos ocupados
    for (int i = 0; i < list_size(marcos_ocupados); i++) {
        t_info_marco* info = list_get(marcos_ocupados, i);
        
        if (info->modificado && info->file_tag) {
            // Escribir página a storage
            void* direccion = memoria_fisica + (info->numero_marco * tam_bloque);
            bool resultado = escribir_bloque_a_storage(query_id,
                                                      info->file_tag->nombre_file,
                                                      info->file_tag->nombre_tag,
                                                      info->numero_pagina,
                                                      direccion);
            
            if (resultado) {
                // Limpiar bit de modificado
                info->modificado = false;
                
                // Actualizar entrada en tabla de páginas
                t_tabla_paginas* tabla = obtener_tabla_paginas(gestor_tablas, info->file_tag);
                t_entrada_pagina* entrada = tabla_buscar_entrada(tabla, info->numero_pagina);
                if (entrada) {
                    entrada->modificado = false;
                }
            } else {
                log_error(logger, "Error al hacer flush de página %d de %s:%s",
                         info->numero_pagina, 
                         info->file_tag->nombre_file,
                         info->file_tag->nombre_tag);
            }
        }
    }
    
    pthread_mutex_unlock(&mutex_memoria);
    return true;
}


char* solicitar_bloque_a_storage(int query_id, char* file_name, char* tag_name, int numero_pagina) {
    log_debug(logger, "Solicitando página %d de %s:%s a Storage", 
              numero_pagina, file_name, tag_name);
    
    // Serializar solicitud
    t_buffer* buffer = serializar_read_bloque(query_id, file_name, tag_name, numero_pagina);
    
    // Enviar a Storage
    crear_y_enviar_paquete(fd_storage, LECTURA_BLOQUE, buffer, logger);
    buffer_destroy(buffer);
    
    // Esperar respuesta
    t_opcode respuesta = recibir_opcode(fd_storage);
    if (respuesta != LECTURA_BLOQUE) {
        log_error(logger, "Error al leer bloque de storage");
        return NULL;
    }
    
    // Recibir el contenido
    t_buffer* buffer_respuesta = recibir_buffer(fd_storage, logger, true);
    
    uint32_t contenido_len;
    char* contenido = buffer_read_string(buffer_respuesta, &contenido_len);
    
    buffer_destroy(buffer_respuesta);
    
    log_debug(logger, "Página %d recibida de Storage (%d bytes)", numero_pagina, contenido_len);
    
    return contenido; // El llamador debe hacer free()
}