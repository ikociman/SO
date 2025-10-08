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