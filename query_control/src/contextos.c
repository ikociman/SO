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