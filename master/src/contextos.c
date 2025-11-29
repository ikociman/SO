#include "contextos.h"

t_buffer* contexto_dispatch(int pid, char* path, int pc){
    // Crear el handshake usando tu estructura t_query_handshake
    uint32_t path_length = strlen(path) + 1;    
    // Calcular tamaño del buffer: 4 bytes (longitud del string) + path + 4 bytes (pc) + 4 bytes (pid)
    uint32_t buffer_size = sizeof(uint32_t) + path_length  + sizeof(int) + sizeof(int);    
    // Crear buffer
    t_buffer* buffer = buffer_create(buffer_size);    
    // Agregar datos al buffer
    buffer_add_int(buffer, pid);
    buffer_add_string(buffer, path_length, path);
    buffer_add_int(buffer, pc);
    return buffer;
}

t_buffer* crear_contexto_read(t_read* lectura){
    // Crear el handshake usando tu estructura t_query_handshake
    uint32_t file_name_length = strlen(lectura->file_name) + 1;    
    uint32_t tag_name_length = strlen(lectura->tag_name) + 1;    
    uint32_t contenido_length = strlen(lectura->contenido) + 1;    
    // Calcular tamaño del buffer: 4 bytes (longitud del string) + path + 4 bytes (pc) + 4 bytes (pid)
    uint32_t buffer_size = sizeof(uint32_t)*3 + file_name_length + tag_name_length + contenido_length;    
    // Crear buffer
    t_buffer* buffer = buffer_create(buffer_size); 
    buffer_add_string(buffer, file_name_length, lectura->file_name);
    buffer_add_string(buffer, tag_name_length, lectura->tag_name);
    buffer_add_string(buffer, contenido_length, lectura->contenido);
    return buffer;
}

t_buffer* crear_contexto_error(t_motivo_finalizacion motivo){
    // Calcular tamaño del buffer: 4 bytes (longitud del string) + path + 4 bytes (pc) + 4 bytes (pid)
    uint32_t buffer_size = sizeof(t_motivo_finalizacion);    
    // Crear buffer
    t_buffer* buffer = buffer_create(buffer_size); 
    buffer_add_motivo(buffer, motivo);
    return buffer;
}

void enviar_error(int fd, t_motivo_finalizacion motivo){
    t_buffer* buffer = crear_contexto_error(motivo);
    crear_y_enviar_paquete(fd, QUERY_FINALIZADA_ERROR, buffer, logger);
}

t_read* get_contexto_read(int fd){
    t_buffer* buffer = recibir_buffer(fd, logger, config->show_errors);
    t_read* lectura = malloc(sizeof(t_read));
    lectura->query_id = buffer_read_int(buffer);
    uint32_t file_name_length;
    lectura->file_name = buffer_read_string(buffer, &file_name_length);
    uint32_t tag_name_length;
    lectura->tag_name = buffer_read_string(buffer, &tag_name_length);
    uint32_t contenido_length;
    lectura->contenido = buffer_read_string(buffer, &contenido_length);
    buffer_destroy(buffer);
    return lectura;
}

t_motivo_finalizacion get_contexto_error(int fd){
    t_buffer* buffer = recibir_buffer(fd, logger, false);
    t_motivo_finalizacion motivo =buffer_read_motivo(buffer);
    return motivo;
}