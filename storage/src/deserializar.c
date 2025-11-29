#include "deserializar.h"

t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer){ //Partiendo desde Buffer
    t_worker_handshake* worker = malloc(sizeof(t_worker_handshake));
    uint32_t length;
    worker->id = strdup(buffer_read_string(buffer, &length));
    log_debug(logger, "Deserialized worker_handshake with id: %s", worker->id);
    // !! No olvides esto mamahuevos, o el leak se apoderad e esta TP de verga.
    buffer_destroy(buffer);
    return worker;
}

t_file* deserializar_file_v2(t_buffer* buffer, int qui){
    t_file* file = malloc(sizeof(t_file));

    if(qui==-1){
        file->query_id = buffer_read_int(buffer);
    }else{
        file->query_id = qui;
    }

    uint32_t length1;
    file->nombre_file = strdup(buffer_read_string(buffer, &length1));

    uint32_t length2;
    // El segundo string enviado corresponde al tag del file
    file->tag = strdup(buffer_read_string(buffer, &length2));

    // Asegurar valores no nulos por si acaso
    if (!file->nombre_file) file->nombre_file = strdup("");
    if (!file->tag) file->tag = strdup("");

    return file;
}

t_file* deserializar_file(t_buffer* buffer){
    t_file* file = malloc(sizeof(t_file));

    file->query_id = buffer_read_int(buffer);

    uint32_t length1;
    file->nombre_file = strdup(buffer_read_string(buffer, &length1));

    uint32_t length2;
    // El segundo string enviado corresponde al tag del file
    file->tag = strdup(buffer_read_string(buffer, &length2));

    // Asegurar valores no nulos por si acaso
    if (!file->nombre_file) file->nombre_file = strdup("");
    if (!file->tag) file->tag = strdup("");

    return file;
}

t_truncar_file* deserializar_truncar_file(t_buffer* buffer){
    t_truncar_file* truncar = malloc(sizeof(t_truncar_file));

    truncar->file = deserializar_file(buffer);

    truncar->tamanio = buffer_read_int(buffer);

    return truncar;
}

t_tag_file* deserializar_tag_file(t_buffer* buffer){
    t_tag_file* tag = malloc(sizeof(t_tag_file));

    tag->file_origen = deserializar_file_v2(buffer, -1);

    tag->file_nuevo = deserializar_file_v2(buffer, tag->file_origen->query_id);

    return tag;
}

t_write_bloque* deserializar_write_file(t_buffer* buffer){
    t_write_bloque* write = malloc(sizeof(t_write_bloque));

    write->file = deserializar_file(buffer);

    write->base = buffer_read_int(buffer);

    uint32_t length;
    write->contenido = strdup(buffer_read_string(buffer, &length));

    return write;
}

t_read_bloque* deserializar_read_bloque(t_buffer* buffer){
    t_read_bloque* read = malloc(sizeof(t_read_bloque));

    read->file = deserializar_file(buffer);

    read->base = buffer_read_int(buffer);

    read->tamanio = buffer_read_int(buffer);

    return read;
}

void liberar_file(t_file* file){
    free(file->nombre_file);
    free(file->tag);
    free(file);
}

