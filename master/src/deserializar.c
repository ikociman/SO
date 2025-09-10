#include "deserializar.h"

t_query_handshake* deserializar_query_handshake(t_buffer* buffer){ //Partiendo desde Buffer
    t_query_handshake* query = malloc(sizeof(t_query_handshake));
    uint32_t length;
    query->path_query = strdup(buffer_read_string(buffer, &length));
    query->prioridad = buffer_read_int(buffer);
    // !! No olvides esto mamahuevos, o el leak se apoderad e esta TP de verga.
    buffer_destroy(buffer);
    return query;
}

t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer){ //Partiendo desde Buffer
    t_worker_handshake* worker = malloc(sizeof(t_worker_handshake));
    uint32_t length;
    worker->id = strdup(buffer_read_string(buffer, &length));
    // !! No olvides esto mamahuevos, o el leak se apoderad e esta TP de verga.
    buffer_destroy(buffer);
    return worker;
}