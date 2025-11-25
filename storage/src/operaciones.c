#include "operaciones.h"

void parsear_operacion(t_worker_handshake* id_worker, int fd){

    log_debug(logger, "Parseador de operaciones iniciado para worker %s (fd=%d)", id_worker->id, fd);
    while(1){
        t_opcode opcode = recibir_opcode(fd);

        if(opcode <= 0 || opcode == ERROR){
            log_debug(logger, "Error o desconexión detectada...");
            break;  // Sale del bucle
        }

        log_debug(logger, "parsear_operacion: recibido opcode=%d en fd=%d", opcode, fd);
        t_buffer* buffer;
        switch (opcode)
        {
        case CREAR_FILE:{
            buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);
            
            crear_file(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;}
        case TRUNCAR_FILE:{
            buffer = recibir_buffer(fd, logger, true);
                t_truncar_file* truncar_file_data = deserializar_truncar_file(buffer);
            
                truncar_file(id_worker, fd, truncar_file_data);

            //LIBERO ESTRUCTURAS
                liberar_file(truncar_file_data->file);
                free(truncar_file_data);
            buffer_destroy(buffer);
            break;}
        case TAG_FILE:{
            buffer = recibir_buffer(fd, logger, true);
            t_tag_file* tag_file = deserializar_tag_file(buffer);
            
            crear_copia(id_worker, fd, tag_file);

            //LIBERO ESTRUCTURAS
            liberar_file(tag_file->file_nuevo);
            liberar_file(tag_file->file_origen);
            buffer_destroy(buffer);
            break;}
        case COMMIT_TAG:{
            buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);
            
            commit_file_tag(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;}
        case ESCRITURA_BLOQUE:{
            buffer = recibir_buffer(fd, logger, true);
            t_write_bloque* write_bloque = deserializar_write_file(buffer);

            escribir_bloque(id_worker, fd, write_bloque);

            //LIBERO ESTRUCTURAS
            liberar_file(write_bloque->file);
            free(write_bloque->contenido);
            free(write_bloque);
            buffer_destroy(buffer);
            break;}
        case LECTURA_BLOQUE:{
            buffer = recibir_buffer(fd, logger, true);
            t_read_bloque* read_bloque = deserializar_read_bloque(buffer);

            leer_bloque(id_worker, fd, read_bloque);

            //LIBERO ESTRUCTURAS
            liberar_file(read_bloque->file);
            free(read_bloque);
            buffer_destroy(buffer);
            break;}
        case ELIMINAR_TAG:{
            buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);

            eliminar_tag_file(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;}
        default:
            log_warning(logger, "Opcode desconocido (%d)...", opcode);
        }
    }

}

void crear_file(t_worker_handshake* id_worker, int fd, t_file* file){

    // 1. VALIDACIÓN: Verificar que NO existe ya
    char* file_path = obtener_path_file(file);
    if (access(file_path, F_OK) == 0) {
        log_error(logger, "Query %d: El File:Tag ya existe: %s:%s", 
                  file->query_id, file->nombre_file, file->tag);
        free(file_path);
        responder_error(fd);
        return;
    }
    free(file_path);

    // 2. CREAR ESTRUCTURA DE DIRECTORIOS

    // Crear directorio del file: /files/<nombre_file>/
    int length_file_dir = snprintf(NULL, 0, "%s/files/%s", config->punto_montaje, file->nombre_file);
    char* file_dir = malloc(length_file_dir + 1);
    snprintf(file_dir, length_file_dir + 1, "%s/files/%s", 
             config->punto_montaje, 
             file->nombre_file);
    
    if (mkdir(file_dir, 0755) != 0 && errno != EEXIST) {
        log_error(logger, "Query %d: No se pudo crear directorio del file: %s (errno=%d)", 
                  file->query_id, file_dir, errno);
        free(file_dir);
        responder_error(fd);
        return;
    }
    free(file_dir);

    // Crear directorio del tag: /files/<nombre_file>/<tag>/
    int length_tag_dir = snprintf(NULL, 0, "%s/files/%s/%s", config->punto_montaje, file->nombre_file, file->tag);
    char* tag_dir = malloc(length_tag_dir + 1);
    snprintf(tag_dir, length_tag_dir + 1, "%s/files/%s/%s", 
             config->punto_montaje, 
             file->nombre_file, 
             file->tag);
    
    if (mkdir(tag_dir, 0755) != 0) {
        if (errno == EEXIST) {
            log_error(logger, "Query %d: El tag ya existe: %s:%s", 
                      file->query_id, file->nombre_file, file->tag);
        } else {
            log_error(logger, "Query %d: No se pudo crear directorio del tag: %s (errno=%d)", 
                      file->query_id, tag_dir, errno);
        }
        free(tag_dir);
        responder_error(fd);
        return;
    }

    // Crear directorio logical_blocks: /files/<nombre_file>/<tag>/logical_blocks/
    int length_logical_dir = snprintf(NULL, 0, "%s/files/%s/%s/logical_blocks", config->punto_montaje, file->nombre_file, file->tag);
    char* logical_dir = malloc(length_logical_dir + 1);
    snprintf(logical_dir, length_logical_dir + 1, "%s/files/%s/%s/logical_blocks", config->punto_montaje, file->nombre_file, file->tag);
    
    if (mkdir(logical_dir, 0755) != 0) {
        log_error(logger, "Query %d: No se pudo crear directorio logical_blocks: %s (errno=%d)", 
                  file->query_id, logical_dir, errno);
        rmdir(tag_dir); // Rollback
        free(tag_dir);
        free(logical_dir);
        responder_error(fd);
        return;
    }

    // 3. CREAR METADATA
    
    // Metadata inicial: tamaño 0, sin bloques, estado WORK_IN_PROGRESS
    t_metadata* meta_new = malloc(sizeof(t_metadata));
    meta_new->tamanio = 0;
    meta_new->bloques_count = 0;
    meta_new->bloques = NULL;
    meta_new->estado = strdup("WORK_IN_PROGRESS");

    if (metadata_write_atomic(tag_dir, meta_new) != 0) {
        log_error(logger, "Query %d: No se pudo crear metadata en %s", 
                  file->query_id, tag_dir);
        
        // Rollback: eliminar directorios creados
        rmdir(logical_dir);
        rmdir(tag_dir);
        free(meta_new->estado);
        free(meta_new->bloques);
        free(meta_new);
        free(tag_dir);
        free(logical_dir);
        responder_error(fd);
        return;
    }

    free(meta_new->estado);
    free(meta_new->bloques);
    free(meta_new);
    free(tag_dir);
    free(logical_dir);

    // 4. LOG Y RESPUESTA
    log_info(logger, "## Query %d - File Creado %s:%s", 
             file->query_id, file->nombre_file, file->tag);

    // Notificar al worker que la operación se completó OK
   
    responder_ok(fd);
     printf("Llegue a responder OK\n");
     printf("fd: %d\n", fd);
}

void truncar_file(t_worker_handshake* id_worker, int fd, t_truncar_file* truncar_file){
    log_info(logger, "Query %d: File Truncado %s:%s %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, truncar_file->tamanio);
    responder_ok(fd);
}

void crear_copia(t_worker_handshake* id_worker, int fd, t_tag_file* tag_file){
    log_info(logger, "Query %d: Tag creado %s:%s", tag_file->file_nuevo->query_id, tag_file->file_nuevo->nombre_file, tag_file->file_nuevo->tag);
}

void commit_file_tag(t_worker_handshake* id_worker, int fd, t_file* file){
    // 1. Verificar que el File:Tag pasado existe
    if (verificar_existencia_file_tag(file) != 0) {
        log_error(logger, "Query %d: El File:Tag no existe: %s:%s", file->query_id, file->nombre_file, file->tag);
        responder_error(fd);
        return;
    }

    // 2. Obtener path del directorio del tag y cargar metadata
    char* dir_path = obtener_path_file(file);

    int meta_path_len = snprintf(NULL, 0, "%s/metadata.config", dir_path);
    char* meta_path = malloc(meta_path_len + 1);
    snprintf(meta_path, meta_path_len + 1, "%s/metadata.config", dir_path);

    t_metadata* meta = metadata_load(meta_path);
    free(meta_path);
    if (meta == NULL) {
        log_error(logger, "Query %d: No se pudo leer metadata de %s:%s", file->query_id, file->nombre_file, file->tag);
        free(dir_path);
        responder_error(fd);
        return;
    }

    // 3. Si ya está COMMITED no hacemos nada
    if (meta->estado && strcmp(meta->estado, "COMMITED") == 0) {
        log_info(logger, "Query %d: Tag ya confirmado (COMMITED) %s:%s", file->query_id, file->nombre_file, file->tag);
        metadata_free(meta);
        free(dir_path);
        responder_ok(fd);
        return;
    }

    // 4. Cambiar estado a COMMITED y persistir
    if (meta->estado) free(meta->estado);
    meta->estado = strdup("COMMITED");

    if (metadata_write_atomic(dir_path, meta) != 0) {
        log_error(logger, "Query %d: No se pudo actualizar metadata a COMMITED para %s:%s", file->query_id, file->nombre_file, file->tag);
        metadata_free(meta);
        free(dir_path);
        responder_error(fd);
        return;
    }
    log_info(logger, "Query %d: Tag confirmado (COMMITED) %s:%s", file->query_id, file->nombre_file, file->tag);

    // 5. DEDUPLICACIÓN: Procesar cada bloque lógico
    for (int i = 0; i < meta->bloques_count; i++) {
        int bloque_fisico_actual = meta->bloques[i];
        
        // Construir path del bloque lógico
        char* path_logico = obtener_bloque_logico(file, i * superblock->block_size);
        if (!path_logico) {
            log_error(logger, "Query %d: No se pudo obtener path del bloque lógico %d", file->query_id, i);
            continue;
        }
        
        // Leer contenido del bloque físico actual
        char* contenido_bloque = leer_de_bloque(path_logico, 0, superblock->block_size);
        if (!contenido_bloque) {
            log_error(logger, "Query %d: No se pudo leer contenido del bloque lógico %d", file->query_id, i);
            free(path_logico);
            continue;
        }
        
        // Calcular hash MD5 del contenido
        char* hash = crypto_md5(contenido_bloque, superblock->block_size);
        free(contenido_bloque);
        
        // Cargar el archivo blocks_hash_index.config
        char* hash_index_path = path_blocks_hash_index(config->punto_montaje);
        t_config* hash_config = config_create(hash_index_path);
        
        // Buscar si ya existe un bloque con este hash
        char* bloque_existente = NULL;
        if (hash_config && config_has_property(hash_config, hash)) {
            bloque_existente = config_get_string_value(hash_config, hash);
        }
        
        if (bloque_existente) {
            // CASO 1: Hash duplicado - Deduplicar
            
            // Extraer número de bloque físico del string "blockXXXX"
            int bloque_fisico_nuevo = atoi(bloque_existente + 5); // "block" tiene 5 caracteres
            
            // Solo deduplicar si el bloque físico es diferente
            if (bloque_fisico_nuevo != bloque_fisico_actual) {
                // Construir path del nuevo bloque físico
                char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
                char* path_fisico_nuevo = path_physical_block(dir_phys, bloque_fisico_nuevo);
                
                // Reapuntar el bloque lógico al bloque físico existente
                if (relink_logical_atomic(path_logico, path_fisico_nuevo) == 0) {
                    log_info(logger, "## Query %d - %s:%s Bloque Lógico %d se reasigna de %d a %d",
                            file->query_id, file->nombre_file, file->tag, 
                            i, bloque_fisico_actual, bloque_fisico_nuevo);
                    
                    // Actualizar metadata con el nuevo bloque físico
                    actualizar_bloque_en_metadata(file, i, bloque_fisico_nuevo);
                    
                    // Liberar el bloque físico antiguo (si ya no tiene referencias)
                    fs_free_block(bloque_fisico_actual);
                } else {
                    log_error(logger, "Query %d: Error al reapuntar bloque lógico %d", file->query_id, i);
                }
                
                free(dir_phys);
                free(path_fisico_nuevo);
            }
        } else {
            // CASO 2: Hash nuevo - Agregar al índice
            
            // Construir el valor para el config: "blockXXXX"
            char block_name[16];
            snprintf(block_name, sizeof(block_name), "block%04d", bloque_fisico_actual);
            
            // Agregar el nuevo hash al archivo
            if (hash_config) {
                config_set_value(hash_config, hash, block_name);
                config_save(hash_config);
            } else {
                // Si no existe el config, crearlo
                FILE* f = fopen(hash_index_path, "a");
                if (f) {
                    fprintf(f, "%s=%s\n", hash, block_name);
                    fclose(f);
                }
            }
        }
        
        if (hash_config) config_destroy(hash_config);
        free(hash_index_path);
        free(hash);
        free(path_logico);
    }
    
    metadata_free(meta);
    free(dir_path);
    responder_ok(fd);
}

void escribir_bloque(t_worker_handshake* id_worker, int fd, t_write_bloque* write_bloque){
     if(verificar_existencia_file_tag(write_bloque->file)!=0){
        log_error(logger, "Query %d: Error de escritura - File:Tag no existente %s:%s", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag);
        // Enviar respuesta de error al worker
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }

    //if(verificar_limite_tamanio_file(write_bloque->file, write_bloque->base, strlen(write_bloque->contenido))!=0){
    //    // Enviar respuesta de error al worker
    //t_opcode respuesta = ERROR;
    //enviar_opcode(fd, respuesta);
    //    return;
    //}

    if(verificar_estado_file_tag(write_bloque->file)!=0){
        // Enviar respuesta de error al worker
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }

    int cantidad_bloques = (write_bloque->base + strlen(write_bloque->contenido)) / superblock->block_size;

    for(int i = 0; i <= cantidad_bloques; i++){
        /* calcular offset para el bloque lógico actual */
        int base_block_offset = i * superblock->block_size;
        char* path_logico = obtener_bloque_logico(write_bloque->file, base_block_offset);

        // Si el bloque lógico no existe en disco, crearlo y linkear al bloque físico correspondiente
        if (access(path_logico, F_OK) != 0) {
            // Intentar obtener el bloque físico que figura en metadata
            int phys = obtener_bloque_fisico(write_bloque->file, i);
            if (phys < 0) {
                // No hay mapping: por defecto enlazamos al bloque físico 0 y agregamos BLOCKS
                phys = 0;
                if (agregar_bloque_en_metadata(write_bloque->file, phys) != 0) {
                    log_error(logger, "Query %d: No se pudo agregar bloque en metadata para %s:%s", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag);
                    free(path_logico);
                    t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
                }
            }

            char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
            char* path_fisico = path_physical_block(dir_phys, phys);

            // Crear link duro
            if (link(path_fisico, path_logico) != 0) {
                if (errno == EEXIST) {
                    // Si ya existe, intentamos unlink y volver a linkear (race benigno)
                    log_warning(logger, "Query %d: link existente, intentar unlink y reintentar: %s", write_bloque->file->query_id, path_logico);
                    if (unlink(path_logico) == 0) {
                        if (link(path_fisico, path_logico) == 0) {
                            log_debug(logger, "Re-link exitoso después de unlink: %s -> %s", path_fisico, path_logico);
                        } else {
                            log_error(logger, "Query %d: Re-link falló %s -> %s (errno=%d)", write_bloque->file->query_id, path_fisico, path_logico, errno);
                            free(dir_phys); free(path_fisico); free(path_logico);
                            t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
                        }
                    } else {
                        log_error(logger, "Query %d: No se pudo unlink previo a relink %s (errno=%d)", write_bloque->file->query_id, path_logico, errno);
                        free(dir_phys); free(path_fisico); free(path_logico);
                        t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
                    }
                } else {
                    log_error(logger, "Query %d: No se pudo linkear %s -> %s (errno=%d)", write_bloque->file->query_id, path_fisico, path_logico, errno);
                    free(dir_phys); free(path_fisico); free(path_logico);
                    t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
                }
            }

            free(dir_phys);
            free(path_fisico);
        }

        if(calcular_numero_hardlink(path_logico) > 2){
            int nuevo_bloque_fisico = fs_alloc_block();
            char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
            char* path_fisico_nuevo = path_physical_block(dir_phys, nuevo_bloque_fisico);

            if (relink_logical_atomic(path_logico, path_fisico_nuevo) != 0) {
                log_error(logger, "relink_logical_atomic fallo: %s => %s (errno=%d: %s)", path_logico, path_fisico_nuevo, errno, strerror(errno));
                t_opcode respuesta = ERROR;
                enviar_opcode(fd, respuesta);
                // frees...
                free(path_fisico_nuevo);
                free(dir_phys);
                free(path_logico);
                return;
            }

            log_debug(logger, "link_logical_to_physical succeeded for %s -> %s", path_logico, path_fisico_nuevo);

            log_debug(logger, "Calling actualizar_bloque_en_metadata for logical index %d -> phys %d", i, nuevo_bloque_fisico);
            if (actualizar_bloque_en_metadata(write_bloque->file, i, nuevo_bloque_fisico) != 0) {
                log_error(logger, "actualizar_bloque_en_metadata failed for %s index %d", write_bloque->file->tag, i);
                free(path_fisico_nuevo);
                free(dir_phys);
                t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
            }
            log_debug(logger, "actualizar_bloque_en_metadata succeeded for index %d", i);

            free(path_fisico_nuevo);
            free(dir_phys);
        }

        if(i == 0 && i == cantidad_bloques){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, 0, strlen(write_bloque->contenido) - (i * superblock->block_size - (write_bloque->base % superblock->block_size)));
            escribir_en_bloque(contenido_a_escribir, path_logico, write_bloque->base);
        } else if(i == 0 ){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, 0, superblock->block_size - (write_bloque->base % superblock->block_size));
            escribir_en_bloque(contenido_a_escribir, path_logico, write_bloque->base);
        } else if(i == cantidad_bloques){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, i * superblock->block_size - (write_bloque->base % superblock->block_size), strlen(write_bloque->contenido) - (i * superblock->block_size - (write_bloque->base % superblock->block_size)));
            escribir_en_bloque(contenido_a_escribir, path_logico, 0);
        } else {
            char* contenido_a_escribir = string_substring(write_bloque->contenido, i * superblock->block_size - (write_bloque->base % superblock->block_size), superblock->block_size);
            escribir_en_bloque(contenido_a_escribir, path_logico, 0);
        }

        free(path_logico);

        enviar_opcode(fd, OK);

        log_info(logger, "Query %d: Escritura en bloque lógico %d de %s:%s realizada con éxito", write_bloque->file->query_id, i, write_bloque->file->nombre_file, write_bloque->file->tag);
    }    

    // Actualizar TAMANIO en metadata si la escritura extendió el archivo
    int final_write_end = write_bloque->base + (int)strlen(write_bloque->contenido);
    char* path_file = obtener_path_file(write_bloque->file);
    t_config* metadata = obtener_metadata_congfig(path_file);
    int tamanio_actual = config_get_int_value(metadata, "TAMANIO");
    config_destroy(metadata);
    free(path_file);
    if (final_write_end > tamanio_actual) {
        actualizar_tamanio_en_metadata(write_bloque->file, final_write_end);
    }
}

void leer_bloque(t_worker_handshake* id_worker, int fd, t_read_bloque* read_bloque){
    if(verificar_existencia_file_tag(read_bloque->file)!=0){
        log_error(logger, "Query %d: Error de lectura - File:Tag no existente %s:%s", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag);
        // Enviar respuesta de error al worker
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }

    if(verificar_limite_tamanio_file(read_bloque->file, read_bloque->base, read_bloque->tamanio)!=0){
        // Enviar respuesta de error al worker
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }

    if(verificar_estado_file_tag(read_bloque->file)!=0){
        log_error(logger, "Query %d: Error de lectura - Estado no COMMITED %s:%s", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag);
        // Enviar respuesta de error al worker
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }

    // lectura en varios bloques si es necesario
    int bs = superblock->block_size;
    int first_block_num = read_bloque->base / bs;
    int base_offset = read_bloque->base % bs;
    int remaining = read_bloque->tamanio;

    char* contenido_total = malloc(read_bloque->tamanio + 1);
    if (!contenido_total) {
        log_error(logger, "Query %d: Error de lectura - No hay memoria para buffer total %s:%s", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag);
    t_opcode respuesta = ERROR;
    enviar_opcode(fd, respuesta);
        return;
    }
    int written_total = 0;

    for (int i = 0; remaining > 0; i++) {
        int bloque_actual_num = first_block_num + i;
        char* path_logico = obtener_bloque_logico(read_bloque->file, bloque_actual_num * bs);
        if (!path_logico) {
            log_error(logger, "Query %d: Error de lectura - No se pudo obtener path bloque lógico %s:%s", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag);
            free(contenido_total);
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            return;
        }

        int offset_in_block = (i == 0) ? base_offset : 0;
        int can_read = (i == 0) ? (bs - base_offset) : bs;
        if (can_read > remaining) can_read = remaining;

        char* contenido_parcial = leer_de_bloque(path_logico, offset_in_block, can_read);
        if (contenido_parcial == NULL) {
            log_error(logger, "Query %d: Error de lectura - No se pudo leer el bloque lógico %s", read_bloque->file->query_id, path_logico);
            free(path_logico);
            free(contenido_total);
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            return;
        }

        memcpy(contenido_total + written_total, contenido_parcial, can_read);
        written_total += can_read;
        remaining -= can_read;

        free(contenido_parcial);
        free(path_logico);
    }

    contenido_total[written_total] = '\0';

    // Enviar el contenido leído al worker
    enviar_contenido(fd, contenido_total);

    free(contenido_total);    
}

void eliminar_tag_file(t_worker_handshake* id_worker, int fd, t_file* file){
    log_info(logger, "Query %d- Tag Eliminado %s:%s", file->query_id, file->nombre_file, file->tag);
}