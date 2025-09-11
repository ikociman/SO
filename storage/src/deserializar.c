#include "deserializar.h"

t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer){ //Partiendo desde Buffer
    t_worker_handshake* worker = malloc(sizeof(t_worker_handshake));
    uint32_t length;
    worker->id = strdup(buffer_read_string(buffer, &length));
    // !! No olvides esto mamahuevos, o el leak se apoderad e esta TP de verga.
    buffer_destroy(buffer);
    return worker;
}

int enviar_paquete(t_paquete* paquete, int socket_servidor) {
    int bytes_enviados = 0;
    
    // Enviar opcode
    bytes_enviados += send(socket_servidor, &(paquete->codigo_operacion), sizeof(uint32_t), 0);
    
    // Enviar tamaño del buffer
    bytes_enviados += send(socket_servidor, &(paquete->buffer->size), sizeof(uint32_t), 0);
    
    // Enviar el contenido del buffer
    bytes_enviados += send(socket_servidor, paquete->buffer->stream, paquete->buffer->size, 0);
    
    return bytes_enviados;
}