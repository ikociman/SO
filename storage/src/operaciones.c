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
}

void truncar_file(t_worker_handshake* id_worker, int fd, t_truncar_file* truncar_file){
    log_info(logger, "Query %d: File Truncado %s:%s %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, truncar_file->tamanio);
}

void crear_copia(t_worker_handshake* id_worker, int fd, t_tag_file* tag_file){
    log_info(logger, "Query %d: Tag creado %s:%s", tag_file->file_nuevo->query_id, tag_file->file_nuevo->nombre_file, tag_file->file_nuevo->tag);
}

void commit_file_tag(t_worker_handshake* id_worker, int fd, t_file* file){
    log_info(logger, "Query %d: Commit de File:Tag %s:%s", file->query_id, file->nombre_file, file->tag);
}

void escribir_bloque(t_worker_handshake* id_worker, int fd, t_write_bloque* write_bloque){
    int nro_bloque;

    log_info(logger, "Query %d: Bloque Lógico Escrito %s:%s - Número de Bloque: %d", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag, nro_bloque);
}

void leer_bloque(t_worker_handshake* id_worker, int fd, t_read_bloque* read_bloque){
    int nro_bloque;

    log_info(logger, "Query %d: Bloque Lógico Leido %s:%s - Número de Bloque: %d", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag, nro_bloque);
}

void eliminar_tag_file(t_worker_handshake* id_worker, int fd, t_file* file){
    log_info(logger, "Query %d- Tag Eliminado %s:%s", file->query_id, file->nombre_file, file->tag);
}