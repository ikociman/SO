#include "operaciones.h"

void parsear_operacion(t_worker_handshake* id_worker, int fd){

    while(1){
        t_opcode opcode = recibir_opcode(fd);

        switch (opcode)
        {
        case CREAR_FILE:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);
            
            crear_file(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;
        case TRUNCAR_FILE:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_truncar_file* truncar_file = deserializar_truncar_file(buffer);
            
            truncar_file(id_worker, fd, truncar_file);

            //LIBERO ESTRUCTURAS
            liberar_file(truncar_file->file);
            free(truncar_file);
            buffer_destroy(buffer);
            break;
        case TAG_FILE:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_tag_file* tag_file = deserializar_tag_file(buffer);
            
            crear_copia(id_worker, fd, tag_file);

            //LIBERO ESTRUCTURAS
            liberar_file(tag_file->file_nuevo);
            liberar_file(tag_file->file_origen);
            buffer_destroy(buffer);
            break;
        case COMMIT_TAG:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);
            
            commit_file_tag(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;
        case ESCRITURA_BLOQUE:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_write_bloque* write_bloque = deserializar_write_file(buffer);

            escribir_bloque(id_worker, fd, write_bloque);

            //LIBERO ESTRUCTURAS
            liberar_file(write_bloque->file);
            free(write_bloque->contenido);
            free(write_bloque);
            buffer_destroy(buffer);
            break;
        case LECTURA_BLOQUE:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_read_bloque* read_bloque = deserializar_read_bloque(buffer);
            
            leer_bloque(id_worker, fd, write_bloque);

            //LIBERO ESTRUCTURAS
            liberar_file(read_bloque->file);
            free(read_bloque);
            buffer_destroy(buffer);
            break;
        case ELIMINAR_TAG:
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_file* file = deserializar_file(buffer);

            eliminar_tag_file(id_worker, fd, file);

            //LIBERO ESTRUCTURAS
            liberar_file(file);
            buffer_destroy(buffer);
            break;
        default:

            break;
        }
    }

}

void crear_file(t_worker_handshake* id_worker, int fd, t_file* file){
    
    log_info(logger, "Query %d- File Creado %s:%s", file->query_id, file->nombre_file, file->tag);

}

void truncar_file(t_worker_handshake* id_worker, fd, t_truncar_file* truncar_file){

    log_info(logger, "Query %d: File Truncado %s:%s %d", truncar_file->file->query_id, truncar_file->file->nombre_file, truncar_file->file->tag, truncar_file->tamanio);

}

void crear_copia(t_worker_handshake* id_worker, int fd, t_tag_file* tag_file){

    log_info(logger, "Query %d: Tag creado %s:%s", tag_file->file_nuevo->query_id, tag_file->file_nuevo->nombre_file, tag_file->file_nuevo->tag);

}

void commit_file_tag(t_worker_handshake* id_worker, int fd, t_file* file){

    log_info(logger, "Query %d: Commit de File:Tag %s:%s", file->query_id, file->nombre_file, file->tag);

}

void escribir_bloque(t_worker_handshake* id_worker, int fd, t_read_bloque* read_bloque){

    int nro_bloque;

    log_info(logger, "Query %d: Bloque Lógico Escrito %s:%s - Número de Bloque: %d", read_bloque->file->query_id, read_bloque->file->nombre_file, read_bloque->file->tag, nro_bloque);

}

void leer_bloque(t_worker_handshake* id_worker, int fd, t_write_bloque* write_bloque){

    int nro_bloque;

    log_info(logger, "Query %d: Bloque Lógico Leido %s:%s - Número de Bloque: %d", write_bloque->file->query_id, write_bloque->file->nombre_file, write_bloque->file->tag, nro_bloque);


}


void eliminar_tag_file(t_worker_handshake* id_worker, int fd, t_file* file){

    log_info(logger, "Query %d- Tag Eliminado %s:%s", file->query_id, file->nombre_file, file->tag);

}
