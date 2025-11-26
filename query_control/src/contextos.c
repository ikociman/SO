#include "contextos.h"

t_buffer* contexto_primer_conexion_con_master(char* path_query, int prioridad){
    // Crear el handshake usando tu estructura t_query_handshake
    uint32_t path_length = strlen(path_query) + 1;    
    // Calcular tamaño del buffer: 4 bytes (longitud del string) + path + 4 bytes (prioridad)
    uint32_t buffer_size = sizeof(uint32_t) + path_length  + sizeof(int);    
    // Crear buffer
    t_buffer* buffer = buffer_create(buffer_size);    
    // Agregar datos al buffer
    buffer_add_string(buffer, path_length, path_query);
    buffer_add_int(buffer, prioridad);
    return buffer;
}

t_read* get_contexto_read(int fd){
    t_buffer* buffer = recibir_buffer(fd, logger, false);
    t_read* lectura = malloc(sizeof(t_read));
    uint32_t file_name_length;
    lectura->file_name = buffer_read_string(buffer, &file_name_length);
    uint32_t tag_name_length;
    lectura->tag_name = buffer_read_string(buffer, &tag_name_length);
    uint32_t contenido_length;
    lectura->contenido = buffer_read_string(buffer, &contenido_length);
    buffer_destroy(buffer);
    return lectura;
}

char* get_contexto_error(int fd){
    t_buffer* buffer = recibir_buffer(fd, logger, false);
    t_motivo_finalizacion motivo;
    if(recv(fd, &motivo, sizeof(t_motivo_finalizacion), MSG_WAITALL) > 0){
        buffer_destroy(buffer);
        return motivo_to_string(motivo);
    }else{
        buffer_destroy(buffer);
        return motivo_to_string(ERROR_DESCONOCIDO);
    }
}