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
        //retardo_operacion
        usleep(config->retardo_operacion * 1000);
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
            if (!buffer || buffer->stream == NULL) {
                log_error(logger, "truncar_file: buffer inválido recibido");
                if (buffer) buffer_destroy(buffer);
                t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta);
                break;
            }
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

    // 1. CREAR ESTRUCTURA DE DIRECTORIOS

    // Crear directorio del file: /files/<nombre_file>/
    int length_file_dir = snprintf(NULL, 0, "%s/files/%s", config->punto_montaje, file->nombre_file);
    char* file_dir = malloc(length_file_dir + 1);
    snprintf(file_dir, length_file_dir + 1, "%s/files/%s", 
             config->punto_montaje, 
             file->nombre_file);
    
    if (mkdir(file_dir, 0755) != 0) {
        if (errno == EEXIST) {
            log_error(logger, "Query %d: El file ya existe: %s", 
                      file->query_id, file->nombre_file);
            enviar_error(fd, ERROR_FILE_PREEXISTENTE);
        } else {
            log_error(logger, "Query %d: No se pudo crear directorio del file: %s (errno=%d)", 
                      file->query_id, file_dir, errno);
            enviar_error(fd, ERROR_DESCONOCIDO);
        }

        free(file_dir);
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
            enviar_error(fd, ERROR_TAG_PREEXISTENTE);
        } else {
            log_error(logger, "Query %d: No se pudo crear directorio del tag: %s (errno=%d)", 
                      file->query_id, tag_dir, errno);
            enviar_error(fd, ERROR_DESCONOCIDO);
        }
        free(tag_dir);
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
}

void truncar_file(t_worker_handshake* id_worker, int fd, t_truncar_file* truncar_file){
    if(verificar_existencia_file_tag(truncar_file->file) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error de truncado - File no existente %s", truncar_file->file->query_id, truncar_file->file->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(truncar_file->file) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error de truncado - Tag no existente %s", truncar_file->file->query_id, truncar_file->file->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
        return;
    }

    if(verificar_estado_file_tag(truncar_file->file)!=0){
        log_error(logger, "Query %d: Error de truncado - Estado COMMITED %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_ESCRITURA_NO_PERMITIDA);
        return;
    }
    log_debug(logger, "truncar_file: iniciando para %s:%s (nuevo tamaño=%d)", truncar_file->file->nombre_file, truncar_file->file->tag, truncar_file->tamanio);
    char* path = obtener_path_file(truncar_file->file);
    log_debug(logger, "truncar_file: path obtenido %s", path);
    char* path_metadata = malloc(strlen(path) + strlen("/metadata.config") + 1);
    sprintf(path_metadata, "%s/metadata.config", path);
    t_metadata* meta = metadata_load(path_metadata);
    log_debug(logger, "truncar_file: metadata_load returned %p", meta);
    if(meta == NULL){
        log_error(logger, "Query %d: Error de truncado - No se pudo leer metadata %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        free(path);
        return;
    }

    int tamanio_original = meta->tamanio;
    log_debug(logger, "truncar_file: tamanio_original=%d, nuevos bloques_count=%d", tamanio_original, meta->bloques_count);

    meta->tamanio = truncar_file->tamanio;

    if(metadata_write_atomic(path, meta)!=0){
        log_error(logger, "Query %d: Error de truncado - No se pudo escribir metadata %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        metadata_free(meta);
        free(path);
        return;
    }

    if(tamanio_original == 0){
        // caso especial: agregar bloques necesarios para el tamanio nuevo apuntando todos al bloque 0
        int bloques_a_agregar = (truncar_file->tamanio + superblock->block_size - 1) / superblock->block_size;
        log_debug(logger, "truncar_file: caso especial tamanio_original==0 -> agregar %d bloques apuntando a 0", bloques_a_agregar);
        for(int i = 0; i < bloques_a_agregar; i++){
            // Agregar bloque 0 a metadata
            meta->bloques = realloc(meta->bloques, sizeof(int) * (meta->bloques_count + 1));
            meta->bloques[meta->bloques_count] = 0;
            meta->bloques_count++;

            // Crear hard link en logical_blocks
            char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
            char* path_fisico = path_physical_block(dir_phys, 0);
            char* path_logico = obtener_bloque_logico(truncar_file->file, (meta->bloques_count - 1) * superblock->block_size);

            if(link(path_fisico, path_logico) != 0){
                log_error(logger, "Query %d: No se pudo crear hard link para nuevo bloque %s -> %s (errno=%d)", truncar_file->file->query_id, path_fisico, path_logico, errno);
                // Enviar respuesta de error al worker
                t_opcode respuesta = ERROR;
                enviar_opcode(fd, respuesta);
                free(dir_phys);
                free(path_fisico);
                free(path_logico);
                metadata_free(meta);
                free(path);
                return;
            }
            log_info(logger, "## Query %d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico 0", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, meta->bloques_count - 1);
        }
        log_debug(logger, "truncar_file: bloques_count ahora=%d, reescribiendo metadata...", meta->bloques_count);
        // Reescribir metadata con bloques actualizados
        if(metadata_write_atomic(path, meta)!=0){
            log_error(logger, "Query %d: Error de truncado - No se pudo actualizar metadata tras eliminar bloques %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
            // Enviar respuesta de error al worker
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            metadata_free(meta);
            free(path);
            return;
        }
    } else if(truncar_file->tamanio < tamanio_original){
        // Calcular bloques a eliminar
        int bloques_a_eliminar = (tamanio_original - truncar_file->tamanio + superblock->block_size - 1) / superblock->block_size;
        log_debug(logger, "truncar_file: eliminar %d bloques (desde %d a %d)", bloques_a_eliminar, meta->bloques_count - bloques_a_eliminar, meta->bloques_count - 1);
        
        for(int i = meta->bloques_count - bloques_a_eliminar; i < meta->bloques_count; i++){
            int bloque_fisico = meta->bloques[i];
            log_debug(logger, "truncar_file: eliminar bloque lógico indice=%d fisico=%d (solo deslinkear)", i, bloque_fisico);
            char* bloque_fisico_path = path_physical_block(path_physical_blocks_dir(config->punto_montaje), bloque_fisico);

            // Obtener path lógico y deslinkearlo del bloque físico
            char* path_logico = obtener_bloque_logico(truncar_file->file, i * superblock->block_size);
            if (path_logico) {
                if (unlink_logical_to_physical(bloque_fisico_path, path_logico) != 0) {
                    log_warning(logger, "Query %d: No se pudo eliminar enlace lógico %s (errno=%d)", truncar_file->file->query_id, path_logico, errno);
                }
                log_info(logger, "## Query %d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, i, bloque_fisico);

            } else {
                log_warning(logger, "Query %d: No se pudo obtener path_logico para indice %d al truncar", truncar_file->file->query_id, i);
            }

            if(calcular_numero_hardlink(bloque_fisico_path) == 1){
                log_debug(logger, "truncar_file: bloque físico %d sin hardlinks restantes, marcar para liberación futura", bloque_fisico);
                if(fs_free_block(bloque_fisico) != 0){
                    log_warning(logger, "Query %d: No se pudo liberar bloque %d en bitmap", truncar_file->file->query_id, bloque_fisico);
                }
                log_info(logger, "## Query %d - Bloque Físico Liberado - Número de Bloque: %d", truncar_file->file->query_id, bloque_fisico);
            }
            free(path_logico);
            free(bloque_fisico_path);

        }
        meta->bloques_count -= bloques_a_eliminar;
        log_debug(logger, "truncar_file: bloques_count ahora=%d, reescribiendo metadata...", meta->bloques_count);
        // Reescribir metadata con bloques actualizados
        if(metadata_write_atomic(path, meta)!=0){
            log_error(logger, "Query %d: Error de truncado - No se pudo actualizar metadata tras eliminar bloques %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
            // Enviar respuesta de error al worker
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            metadata_free(meta);
            free(path);
            return;
        }
    } else if(truncar_file->tamanio > tamanio_original){
        // Calcular bloques a agregar
        int bloques_a_agregar = (truncar_file->tamanio - tamanio_original + superblock->block_size - 1) / superblock->block_size;
        log_debug(logger, "truncar_file: agregar %d bloques", bloques_a_agregar);
        for(int i = 0; i < bloques_a_agregar; i++){
            int nuevo_bloque = fs_alloc_block();
            log_info(logger, "## Query %d - Bloque Físico Reservado - Número de Bloque: %d", truncar_file->file->query_id, nuevo_bloque);
            log_debug(logger, "truncar_file: fs_alloc_block returned %d", nuevo_bloque);
            if(nuevo_bloque < 0){
                log_error(logger, "Query %d: Error de truncado - No se pudo asignar nuevo bloque %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
                // Enviar respuesta de error al worker
                enviar_error(fd, ERROR_ESPACIO_INSUFICIENTE);
                metadata_free(meta);
                free(path);
                return;
            }
            // Agregar bloque a metadata
            meta->bloques = realloc(meta->bloques, sizeof(int) * (meta->bloques_count + 1));
            meta->bloques[meta->bloques_count] = nuevo_bloque;
            meta->bloques_count++;

            // Crear hard link en logical_blocks
            char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
            char* path_fisico = path_physical_block(dir_phys, nuevo_bloque);
            char* path_logico = obtener_bloque_logico(truncar_file->file, (meta->bloques_count - 1) * superblock->block_size);
            log_debug(logger, "truncar_file: link %s -> %s", path_fisico, path_logico);

            if (link(path_fisico, path_logico) != 0) {
                log_error(logger, "Query %d: No se pudo crear hard link para nuevo bloque %s -> %s (errno=%d)", truncar_file->file->query_id, path_fisico, path_logico, errno);
                // Enviar respuesta de error al worker
                t_opcode respuesta = ERROR;
                enviar_opcode(fd, respuesta);
                free(dir_phys);
                free(path_fisico);
                free(path_logico);
                metadata_free(meta);
                free(path);
                return;
            }
            log_info(logger, "## Query %d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, meta->bloques_count - 1, nuevo_bloque);

            free(dir_phys);
            free(path_fisico);
            free(path_logico);
        }
        // Reescribir metadata con bloques actualizados
    log_debug(logger, "truncar_file: reescribiendo metadata tras agregar bloques, bloques_count=%d", meta->bloques_count);
        if(metadata_write_atomic(path, meta)!=0){
            log_error(logger, "Query %d: Error de truncado - No se pudo actualizar metadata tras agregar bloques %s:%s", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag);
            // Enviar respuesta de error al worker
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            metadata_free(meta);
            free(path);
            return;
        }
    } 

    enviar_opcode(fd, OK);


    log_info(logger, "## Query %d - File Truncado %s:%s - Tamaño: %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, truncar_file->tamanio);
}

void crear_copia(t_worker_handshake* id_worker, int fd, t_tag_file* tag_file){
    // 1. Verificar que el File:Tag de origen existe
    if(verificar_existencia_file_tag(tag_file->file_origen) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error al copiar - File no existente %s", tag_file->file_origen->query_id, tag_file->file_origen->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(tag_file->file_origen) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error al copiar - Tag de origen no existente %s", tag_file->file_origen->query_id, tag_file->file_origen->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
        return;
    }

    // 2. Verificar que el nuevo File:Tag no exista
    if (verificar_existencia_file_tag(tag_file->file_nuevo) == FILE_Y_TAG_EXISTEN) {
        log_error(logger, "Query %d: El File:Tag destino ya existe: %s:%s", 
                  tag_file->file_nuevo->query_id, 
                  tag_file->file_nuevo->nombre_file, 
                  tag_file->file_nuevo->tag);

        enviar_error(fd, ERROR_TAG_PREEXISTENTE);
        return;
    }

    // 3. Cargar metadata del origen
    char* path_origen = obtener_path_file(tag_file->file_origen);
    
    int meta_path_len = snprintf(NULL, 0, "%s/metadata.config", path_origen);
    char* meta_path_origen = malloc(meta_path_len + 1);
    snprintf(meta_path_origen, meta_path_len + 1, "%s/metadata.config", path_origen);
    
    t_metadata* meta_origen = metadata_load(meta_path_origen);
    free(meta_path_origen);
    
    if (meta_origen == NULL) {
        log_error(logger, "Query %d: No se pudo leer metadata del origen %s:%s", 
                  tag_file->file_origen->query_id, 
                  tag_file->file_origen->nombre_file, 
                  tag_file->file_origen->tag);
        free(path_origen);
        responder_error(fd);
        return;
    }

    // Crear directorio del file destino si no existe
    int length_file_dir = snprintf(NULL, 0, "%s/files/%s", 
                                   config->punto_montaje, 
                                   tag_file->file_nuevo->nombre_file);
    char* file_dir_nuevo = malloc(length_file_dir + 1);
    snprintf(file_dir_nuevo, length_file_dir + 1, "%s/files/%s", 
             config->punto_montaje, 
             tag_file->file_nuevo->nombre_file);
    
    if (mkdir(file_dir_nuevo, 0755) != 0 && errno != EEXIST) {
        log_error(logger, "Query %d: No se pudo crear directorio del file: %s (errno=%d)", 
                  tag_file->file_nuevo->query_id, file_dir_nuevo, errno);
        free(file_dir_nuevo);
        free(path_origen);
        metadata_free(meta_origen);
        responder_error(fd);
        return;
    }
    free(file_dir_nuevo);

    // Crear directorio del tag destino
    char* path_destino = obtener_path_file(tag_file->file_nuevo);
    
    if (mkdir(path_destino, 0755) != 0) {
        log_error(logger, "Query %d: No se pudo crear directorio del tag: %s (errno=%d)", 
                  tag_file->file_nuevo->query_id, path_destino, errno);
        free(path_destino);
        free(path_origen);
        metadata_free(meta_origen);
        responder_error(fd);
        return;
    }

    // Crear directorio logical_blocks
    int length_logical_dir = snprintf(NULL, 0, "%s/logical_blocks", path_destino);
    char* logical_dir_nuevo = malloc(length_logical_dir + 1);
    snprintf(logical_dir_nuevo, length_logical_dir + 1, "%s/logical_blocks", path_destino);
    
    if (mkdir(logical_dir_nuevo, 0755) != 0) {
        log_error(logger, "Query %d: No se pudo crear directorio logical_blocks: %s (errno=%d)", 
                  tag_file->file_nuevo->query_id, logical_dir_nuevo, errno);
        rmdir(path_destino); // Rollback
        free(logical_dir_nuevo);
        free(path_destino);
        free(path_origen);
        metadata_free(meta_origen);
        responder_error(fd);
        return;
    }

    // 5. Copiar bloques logicos (usando hardlinks)
    char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
    
    for (int i = 0; i < meta_origen->bloques_count; i++) {
        int bloque_fisico = meta_origen->bloques[i];
        
        // Path del bloque físico
        char* path_fisico = path_physical_block(dir_phys, bloque_fisico);
        
        // Path del bloque lógico destino (con padding de 6 dígitos)
        int needed = snprintf(NULL, 0, "%s/%06d.dat", logical_dir_nuevo, i);
        char* path_logico_nuevo = malloc(needed + 1);
        snprintf(path_logico_nuevo, needed + 1, "%s/%06d.dat", logical_dir_nuevo, i);
        
        // Crear hardlink del bloque lógico al bloque físico
        if (link(path_fisico, path_logico_nuevo) != 0) {
            log_error(logger, "Query %d: No se pudo crear hardlink %s -> %s (errno=%d)", 
                      tag_file->file_nuevo->query_id, path_fisico, path_logico_nuevo, errno);
            
            // Rollback: eliminar todo lo creado
            for (int j = 0; j < i; j++) {
                int len = snprintf(NULL, 0, "%s/%06d.dat", logical_dir_nuevo, j);
                char* path_to_remove = malloc(len + 1);
                snprintf(path_to_remove, len + 1, "%s/%06d.dat", logical_dir_nuevo, j);
                unlink(path_to_remove);
                free(path_to_remove);
            }
            rmdir(logical_dir_nuevo);
            rmdir(path_destino);
            
            free(path_logico_nuevo);
            free(path_fisico);
            free(dir_phys);
            free(logical_dir_nuevo);
            free(path_destino);
            free(path_origen);
            metadata_free(meta_origen);
            responder_error(fd);
            return;
        }
        
        log_info(logger, "## Query %d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d",
                 tag_file->file_nuevo->query_id,
                 tag_file->file_nuevo->nombre_file,
                 tag_file->file_nuevo->tag,
                 i, bloque_fisico);
        
        free(path_logico_nuevo);
        free(path_fisico);
    }
    
    free(dir_phys);
    free(logical_dir_nuevo);

    // 6. Crear metadata del destino con estado WORK_IN_PROGRESS
    t_metadata* meta_nuevo = malloc(sizeof(t_metadata));
    meta_nuevo->tamanio = meta_origen->tamanio;
    meta_nuevo->bloques_count = meta_origen->bloques_count;
    
    // Copiar array de bloques
    if (meta_origen->bloques_count > 0) {
        meta_nuevo->bloques = malloc(sizeof(int) * meta_origen->bloques_count);
        memcpy(meta_nuevo->bloques, meta_origen->bloques, 
               sizeof(int) * meta_origen->bloques_count);
    } else {
        meta_nuevo->bloques = NULL;
    }
    
    meta_nuevo->estado = strdup("WORK_IN_PROGRESS");

    if (metadata_write_atomic(path_destino, meta_nuevo) != 0) {
        log_error(logger, "Query %d: No se pudo crear metadata en %s", 
                  tag_file->file_nuevo->query_id, path_destino);
        
        // Rollback completo
        for (int i = 0; i < meta_origen->bloques_count; i++) {
            int len = snprintf(NULL, 0, "%s/logical_blocks/%06d.dat", path_destino, i);
            char* path_to_remove = malloc(len + 1);
            snprintf(path_to_remove, len + 1, "%s/logical_blocks/%06d.dat", path_destino, i);
            unlink(path_to_remove);
            free(path_to_remove);
        }
        
        int len = snprintf(NULL, 0, "%s/logical_blocks", path_destino);
        char* logical_dir = malloc(len + 1);
        snprintf(logical_dir, len + 1, "%s/logical_blocks", path_destino);
        rmdir(logical_dir);
        free(logical_dir);
        
        rmdir(path_destino);
        
        metadata_free(meta_nuevo);
        metadata_free(meta_origen);
        free(path_destino);
        free(path_origen);
        responder_error(fd);
        return;
    }

    // 7. Limpieza y respuesta ok
    metadata_free(meta_nuevo);
    metadata_free(meta_origen);
    free(path_destino);
    free(path_origen);

    log_info(logger, "## Query %d - Tag creado %s:%s", 
             tag_file->file_nuevo->query_id, 
             tag_file->file_nuevo->nombre_file, 
             tag_file->file_nuevo->tag);
   responder_ok(fd);
}

void commit_file_tag(t_worker_handshake* id_worker, int fd, t_file* file){
    // 1. Verificar que el File:Tag pasado existe
    if(verificar_existencia_file_tag(file) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error al copiar - File no existente %s", file->query_id, file->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(file) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error al copiar - Tag de origen no existente %s", file->query_id, file->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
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
        
        char* path_logico = obtener_bloque_logico(file, i * superblock->block_size);
        if (!path_logico) {
            log_warning(logger, "Query %d: No se pudo obtener path del bloque lógico %d, se omite", 
                       file->query_id, i);
            continue;
        }
        
        char* contenido_bloque = leer_de_bloque(path_logico, 0, superblock->block_size);
        if (!contenido_bloque) {
            log_warning(logger, "Query %d: Error de lectura de bloque lógico %d, se omite", 
                       file->query_id, i);
            free(path_logico);
            continue;
        }
        
        char* hash = crypto_md5(contenido_bloque, superblock->block_size);
        free(contenido_bloque);
        
        char* hash_index_path = path_blocks_hash_index(config->punto_montaje);
        t_config* hash_config = config_create(hash_index_path);
        
        char* bloque_existente = NULL;
        if (hash_config && config_has_property(hash_config, hash)) {
            bloque_existente = config_get_string_value(hash_config, hash);
        }
        
        if (bloque_existente) {
            // CASO 1: Hash duplicado - Deduplicar
            int bloque_fisico_nuevo = atoi(bloque_existente + 5);
            
            if (bloque_fisico_nuevo != bloque_fisico_actual) {
                char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
                char* path_fisico_nuevo = path_physical_block(dir_phys, bloque_fisico_nuevo);
                char* path_fisico_actual = path_physical_block(dir_phys, bloque_fisico_actual);
                
                if (relink_logical_atomic(path_logico, path_fisico_nuevo) == 0) {
                    log_info(logger, "## Query %d - %s:%s Bloque Lógico %d se reasigna de %d a %d",
                            file->query_id, file->nombre_file, file->tag, 
                            i, bloque_fisico_actual, bloque_fisico_nuevo);
                    
                    actualizar_bloque_en_metadata(file, i, bloque_fisico_nuevo);
                    
                    if (calcular_numero_hardlink(path_fisico_actual) == 1) {
                        fs_free_block(bloque_fisico_actual);
                        log_info(logger, "## Query %d - Bloque Físico Liberado - Número de Bloque: %d", 
                                file->query_id, bloque_fisico_actual);
                    }
                } else {
                    log_warning(logger, "Query %d: Error al reapuntar bloque lógico %d, se omite", 
                              file->query_id, i);
                }
                
                free(path_fisico_actual);
                free(path_fisico_nuevo);
                free(dir_phys);
            }
        } else {
            // CASO 2: Hash nuevo - Agregar al índice
            char block_name[16];
            snprintf(block_name, sizeof(block_name), "block%04d", bloque_fisico_actual);
            
            if (hash_config) {
                config_set_value(hash_config, hash, block_name);
                config_save(hash_config);
            } else {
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

    log_info(logger, "##<Query %d> - Commit de %s:%s", file->query_id, file->nombre_file, file->tag);
    
    metadata_free(meta);
    free(dir_path);
    responder_ok(fd);
}

void escribir_bloque(t_worker_handshake* id_worker, int fd, t_write_bloque* write_bloque){
    if(verificar_existencia_file_tag(write_bloque->file) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error al copiar - File no existente %s", write_bloque->file->query_id, write_bloque->file->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(write_bloque->file) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error al copiar - Tag de origen no existente %s", write_bloque->file->query_id, write_bloque->file->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
        return;
    }

    if(verificar_limite_tamanio_file(write_bloque->file, write_bloque->base, strlen(write_bloque->contenido))!=0){
        log_error(logger, "Query %d: Error al escribir - Fuera de limite", write_bloque->file->query_id);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FUERA_DE_LIMITE);
        return;
    }

    if(verificar_estado_file_tag(write_bloque->file)!=0){
        log_error(logger, "Query %d: Error de escritura - Estado COMMITED %s:%s", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag);
        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_ESCRITURA_NO_PERMITIDA);
        return;
    }

    int bs = superblock->block_size;
    int content_len = strlen(write_bloque->contenido);
    int first_block = write_bloque->base / bs;
    int cantidad_bloques;
    if (content_len == 0) {
        cantidad_bloques = 0;
    } else {
        int last_block = (write_bloque->base + content_len - 1) / bs;
        cantidad_bloques = last_block - first_block; // number of additional blocks beyond first
        /* note: loop iterates i=0..cantidad_bloques inclusive to cover all blocks */
    }

    for(int i = 0; i <= cantidad_bloques; i++){
        /* calcular offset para el bloque lógico actual */
        int base_block_offset = (first_block + i) * superblock->block_size;
        char* path_logico = obtener_bloque_logico(write_bloque->file, write_bloque->base + i * superblock->block_size);

        log_debug(logger, "escribir_bloque: path lógico para bloque %d es %s", first_block + i, path_logico);

        log_debug(logger, "escribir_bloque: procesando bloque lógico %d (offset=%d), numero hardlink=%d", first_block + i, base_block_offset, calcular_numero_hardlink(path_logico));

        // Si el bloque logico tiene mas de 2 hardlinks o es el unico bloque que apunta al bloque fisico 0 (el nuemro de hardlinks del bloque fisico 0 es)
        if(calcular_numero_hardlink(path_logico) > 2 || obtener_bloque_fisico(write_bloque->file, write_bloque->base + i * superblock->block_size) == 0){
            int nuevo_bloque_fisico = fs_alloc_block();
            log_info(logger, "## Query %d - Bloque Físico Reservado - Número de Bloque: %d", write_bloque->file->query_id, nuevo_bloque_fisico);
            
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
            log_info(logger, "## Query %d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico anterior y se creó el hard link al nuevo bloque físico %d", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag, first_block + i, nuevo_bloque_fisico);

            log_debug(logger, "link_logical_to_physical succeeded for %s -> %s", path_logico, path_fisico_nuevo);

            log_debug(logger, "Calling actualizar_bloque_en_metadata for logical index %d -> phys %d", first_block + i, nuevo_bloque_fisico);
            if (actualizar_bloque_en_metadata(write_bloque->file, first_block + i, nuevo_bloque_fisico) != 0) {
                log_error(logger, "actualizar_bloque_en_metadata failed for %s index %d", write_bloque->file->tag, i);
                free(path_fisico_nuevo);
                free(dir_phys);
                t_opcode respuesta = ERROR; enviar_opcode(fd, respuesta); return;
            }
            log_debug(logger, "actualizar_bloque_en_metadata succeeded for index %d", base_block_offset);

            free(path_fisico_nuevo);
            free(dir_phys);
        }

        /* compute offset within the logical block for this write fragment */
        int offset_in_block = (i == 0) ? (write_bloque->base % superblock->block_size) : 0;

        if(i == 0 && i == cantidad_bloques){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, 0, strlen(write_bloque->contenido) - (i * superblock->block_size - (write_bloque->base % superblock->block_size)));
            escribir_en_bloque(contenido_a_escribir, path_logico, offset_in_block);
        } else if(i == 0 ){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, 0, superblock->block_size - (write_bloque->base % superblock->block_size));
            escribir_en_bloque(contenido_a_escribir, path_logico, offset_in_block);
        } else if(i == cantidad_bloques){
            char* contenido_a_escribir = string_substring(write_bloque->contenido, i * superblock->block_size - (write_bloque->base % superblock->block_size), strlen(write_bloque->contenido) - (i * superblock->block_size - (write_bloque->base % superblock->block_size)));
            escribir_en_bloque(contenido_a_escribir, path_logico, offset_in_block);
        } else {
            char* contenido_a_escribir = string_substring(write_bloque->contenido, i * superblock->block_size - (write_bloque->base % superblock->block_size), superblock->block_size);
            escribir_en_bloque(contenido_a_escribir, path_logico, offset_in_block);
        }

        free(path_logico);

        enviar_opcode(fd, OK);
        //Bloque Lógico Escrito: “##<QUERY_ID> - Bloque Lógico Escrito <NOMBRE_FILE>:<TAG> - Número de Bloque: <BLOQUE>”
        log_info(logger, "Query %d: Bloque Lógico Escrito %s:%s - Número de Bloque: %d", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag, first_block + i);

        //log_info(logger, "Query %d: Escritura en bloque lógico %d de %s:%s realizada con éxito", write_bloque->file->query_id, first_block + i, write_bloque->file->nombre_file, write_bloque->file->tag);
    }

}

void leer_bloque(t_worker_handshake* id_worker, int fd, t_read_bloque* read_bloque){
    if(verificar_existencia_file_tag(read_bloque->file) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error al copiar - File no existente %s", read_bloque->file->query_id, read_bloque->file->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(read_bloque->file) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error al copiar - Tag de origen no existente %s", read_bloque->file->query_id, read_bloque->file->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
        return;
    }

    if(verificar_limite_tamanio_file(read_bloque->file, read_bloque->base, read_bloque->tamanio)!=0){
        log_error(logger, "Query %d: Error al leer - Fuera de limite", read_bloque->file->query_id);
        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FUERA_DE_LIMITE);
        return;
    }

    // if(verificar_estado_file_tag(read_bloque->file)!=0){
    //     log_error(logger, "Query %d: Error de lectura - Estado no COMMITED %s:%s", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag);
    //     // Enviar respuesta de error al worker
    // t_opcode respuesta = ERROR;
    // enviar_opcode(fd, respuesta);
    //     return;
    // }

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
        //Bloque Lógico Leído: “##<QUERY_ID> - Bloque Lógico Leído <NOMBRE_FILE>:<TAG> - Número de Bloque: <BLOQUE>”
        log_info(logger, "Query %d: Bloque Lógico Leído %s:%s - Número de Bloque: %d", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag, bloque_actual_num);

        memcpy(contenido_total + written_total, contenido_parcial, can_read);
        written_total += can_read;
        remaining -= can_read;

        free(contenido_parcial);
        free(path_logico);
    }

    contenido_total[written_total] = '\0';

    // Enviar el contenido leído al worker
    enviar_contenido(fd, contenido_total);

    log_info(logger, "Query %d: Lectura de %d bytes en %s:%s realizada con éxito", read_bloque->file->query_id, read_bloque->tamanio, read_bloque->file->nombre_file, read_bloque->file->tag);

    free(contenido_total);    
}

void eliminar_tag_file(t_worker_handshake* id_worker, int fd, t_file* file){
    /* Eliminar un tag
    Esta operación eliminará el directorio correspondiente al File:Tag indicado. Al realizar esta operación, si el bloque físico al que apunta cada bloque lógico eliminado no es referenciado por ningún otro File:Tag, deberá ser marcado como libre en el bitmap.
     */

    if(verificar_existencia_file_tag(file) == FILE_NO_EXISTE){
        log_error(logger, "Query %d: Error al copiar - File no existente %s", file->query_id, file->nombre_file);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_FILE_INEXISTENTE);
        return;
    } else if (verificar_existencia_file_tag(file) == TAG_NO_EXISTE) {
        log_error(logger, "Query %d: Error al copiar - Tag de origen no existente %s", file->query_id, file->tag);

        // Enviar respuesta de error al worker
        enviar_error(fd, ERROR_TAG_INEXISTENTE);
        return;
    }

    if(verificar_estado_file_tag(file)==0){
        log_error(logger, "Query %d: Error al eliminar tag - Estado no COMMITED %s:%s", file->query_id, file->nombre_file, file->tag);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        return;
    }

    char* path = obtener_path_file(file);
    char* path_metadata = malloc(strlen(path) + strlen("/metadata.config") + 1);
    sprintf(path_metadata, "%s/metadata.config", path);
    t_metadata* meta = metadata_load(path_metadata);
    if(meta == NULL){
        log_error(logger, "Query %d: Error al eliminar tag - No se pudo leer metadata %s:%s", file->query_id, file->nombre_file, file->tag);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        return;
    }
    // Eliminar bloques lógicos y liberar bloques físicos si es necesario
    for(int i = 0; i < meta->bloques_count; i++){
        int bloque_fisico = meta->bloques[i];
        char* path_logico = obtener_bloque_logico(file, i * superblock->block_size);
        if (!path_logico) {
            log_error(logger, "Query %d: Error al eliminar tag - No se pudo obtener path bloque lógico %s:%d", file->query_id, file->nombre_file, bloque_fisico);
            // Enviar respuesta de error al worker
            t_opcode respuesta = ERROR;
            enviar_opcode(fd, respuesta);
            return;
        }

        char* bloque_fisico_path = path_physical_block(path_physical_blocks_dir(config->punto_montaje), bloque_fisico);

        // Eliminar enlace lógico al bloque físico
        if (unlink_logical_to_physical(bloque_fisico_path, path_logico) != 0) {
            log_warning(logger, "Query %d: No se pudo eliminar enlace lógico %s (errno=%d)", file->query_id, path_logico, errno);
        }
        log_info(logger, "## Query %d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", file->query_id, file->nombre_file, file->tag, i, bloque_fisico);

        if(calcular_numero_hardlink(bloque_fisico_path) == 1){
                log_debug(logger, "truncar_file: bloque físico %d sin hardlinks restantes, marcar para liberación futura", bloque_fisico);
                if(fs_free_block(bloque_fisico) != 0){
                    log_warning(logger, "Query %d: No se pudo liberar bloque %d en bitmap", file->query_id, bloque_fisico);
                }
                log_info(logger, "## Query %d - Bloque Físico Liberado - Número de Bloque: %d", file->query_id, bloque_fisico);
            }

        free(path_logico);
        free(bloque_fisico_path);
    }
    metadata_free(meta);
    // Eliminar directorio de logical_blocks
    char* logical_blocks_dir = malloc(strlen(path) + strlen("/logical_blocks") + 1);
    sprintf(logical_blocks_dir, "%s/logical_blocks", path);
    //Para este punto el directorio logical_blocks ya debería estar vacío
    if(rmdir(logical_blocks_dir) != 0){
        log_error(logger, "Query %d: Error al eliminar tag - No se pudo eliminar directorio logical_blocks %s (errno=%d)", file->query_id, logical_blocks_dir, errno);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        free(logical_blocks_dir);
        free(path);
        return;
    }
    free(logical_blocks_dir);

    // Eliminar metadata
    char* metadata_path = malloc(strlen(path) + strlen("/metadata.config") + 1);
    sprintf(metadata_path, "%s/metadata.config", path);
    if(remove(metadata_path) != 0){
        log_error(logger, "Query %d: Error al eliminar tag - No se pudo eliminar metadata %s (errno=%d)", file->query_id, metadata_path, errno);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        free(metadata_path);
        free(path);
        return;
    }
    free(metadata_path);

    // Eliminar directorio del tag
    if(rmdir(path) != 0){
        log_error(logger, "Query %d: Error al eliminar tag - No se pudo eliminar directorio %s (errno=%d)", file->query_id, path, errno);
        // Enviar respuesta de error al worker
        t_opcode respuesta = ERROR;
        enviar_opcode(fd, respuesta);
        free(path);
        return;
    }

    free(path);
    // Enviar respuesta OK al worker    
    t_opcode respuesta = OK;
    enviar_opcode(fd, respuesta);

    log_info(logger, "Query %d- Tag Eliminado %s:%s", file->query_id, file->nombre_file, file->tag);
}