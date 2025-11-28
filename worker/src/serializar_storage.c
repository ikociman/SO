#include "serializar_storage.h"
#include <string.h>

t_buffer* serializar_crear_file(int query_id, char* nombre_file, char* tag) {
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
    uint32_t buffer_size = sizeof(int) + sizeof(uint32_t) + len_file + sizeof(uint32_t) + len_tag;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    
    return buffer;
}

t_buffer* serializar_truncar_file(int query_id, char* nombre_file, char* tag, int tamanio) {
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
    uint32_t buffer_size = sizeof(int) * 2 + sizeof(uint32_t) + len_file + sizeof(uint32_t) + len_tag;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    buffer_add_int(buffer, tamanio);
    
    return buffer;
}

t_buffer* serializar_write_bloque(int query_id, char* nombre_file, char* tag, int nro_bloque, void* contenido, int tam_contenido) {
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
   
    int base = nro_bloque * tam_bloque;
    
    
    uint32_t buffer_size = sizeof(int) * 2 +                    // query_id, base
                           sizeof(uint32_t) + len_file +         // file
                           sizeof(uint32_t) + len_tag +          // tag
                           sizeof(uint32_t) + (uint32_t)tam_contenido;  
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    buffer_add_int(buffer, base);
    
    
    buffer_add_uint32(buffer, (uint32_t)tam_contenido);  
    buffer_add(buffer, contenido, (uint32_t)tam_contenido);  
    
    return buffer;
}

t_buffer* serializar_read_bloque(int query_id, char* nombre_file, char* tag, int nro_bloque) {
    // Convertir número de bloque a offset (base)
    int base = nro_bloque * tam_bloque;
    int tamanio = tam_bloque;
    
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
    uint32_t buffer_size = sizeof(int) * 3 +           // query_id, base, tamanio
                           sizeof(uint32_t) + len_file + 
                           sizeof(uint32_t) + len_tag;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    buffer_add_int(buffer, base);
    buffer_add_int(buffer, tamanio);
    
    return buffer;
}

t_buffer* serializar_tag_file(int query_id, char* file_origen, char* tag_origen, char* file_destino, char* tag_destino) {
    uint32_t len_file_origen = strlen(file_origen ? file_origen : "") + 1;
    uint32_t len_tag_origen = strlen(tag_origen ? tag_origen : "") + 1;
    uint32_t len_file_destino = strlen(file_destino ? file_destino : "") + 1;
    uint32_t len_tag_destino = strlen(tag_destino ? tag_destino : "") + 1;
    
    uint32_t buffer_size = sizeof(int) + 
                           sizeof(uint32_t) + len_file_origen + 
                           sizeof(uint32_t) + len_tag_origen +
                           sizeof(uint32_t) + len_file_destino + 
                           sizeof(uint32_t) + len_tag_destino;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file_origen, file_origen ? file_origen : "");
    buffer_add_string(buffer, len_tag_origen, tag_origen ? tag_origen : "");
    buffer_add_string(buffer, len_file_destino, file_destino ? file_destino : "");
    buffer_add_string(buffer, len_tag_destino, tag_destino ? tag_destino : "");
    
    return buffer;
}

t_buffer* serializar_commit_tag(int query_id, char* nombre_file, char* tag) {
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
    uint32_t buffer_size = sizeof(int) + sizeof(uint32_t) + len_file + sizeof(uint32_t) + len_tag;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    
    return buffer;
}

t_buffer* serializar_delete_tag(int query_id, char* nombre_file, char* tag) {
    uint32_t len_file = strlen(nombre_file ? nombre_file : "") + 1;
    uint32_t len_tag = strlen(tag ? tag : "") + 1;
    
    uint32_t buffer_size = sizeof(int) + sizeof(uint32_t) + len_file + sizeof(uint32_t) + len_tag;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, len_file, nombre_file ? nombre_file : "");
    buffer_add_string(buffer, len_tag, tag ? tag : "");
    
    return buffer;
}

char* deserializar_lectura_bloque(t_buffer* buffer) {
    if (!buffer || !buffer->stream) {
        return NULL;
    }
    
    char* contenido = malloc(buffer->size + 1);
    memcpy(contenido, buffer->stream, buffer->size);
    contenido[buffer->size] = '\0';
    
    return contenido;
}
