
#include <worker.h>

/*int enviar_paquete(t_paquete* paquete, int fd) {
    int bytes_enviados = 0;
    int total_bytes = 0;
    
    // 1. Enviar el opcode
    bytes_enviados = send(fd, &(paquete->codigo_operacion), sizeof(t_opcode), 0);
    if (bytes_enviados <= 0) return -1;
    total_bytes += bytes_enviados;
    
    // 2. Enviar el tamaño del buffer
    bytes_enviados = send(fd, &(paquete->buffer->size), sizeof(uint32_t), 0);
    if (bytes_enviados <= 0) return -1;
    total_bytes += bytes_enviados;
    
    // 3. Enviar el contenido del buffer
    bytes_enviados = send(fd, paquete->buffer->stream, paquete->buffer->size, 0);
    if (bytes_enviados <= 0) return -1;
    total_bytes += bytes_enviados;
    
    return total_bytes;
}*/

bool conectar_a_storage(void) {
    log_info(logger, "Conectando a Storage...");

    int fd_storage = conectar_a_servidor(config->ip_storage, config->puerto_storage);
    if (fd_storage == -1) {
        log_error(logger, "Error conectando a Storage");
        return false;
    }

    log_info(logger, "Conectado a Storage exitosamente");

    uint32_t buffer_size = sizeof(uint32_t) + strlen(worker_id) + 1;
    t_buffer* buffer = buffer_create(buffer_size);
    buffer_add_string(buffer, strlen(worker_id) + 1, worker_id);

    t_paquete* paquete = crear_paquete(HANDSHAKE, buffer);
    if (!paquete) {
        log_error(logger, "Error creando paquete de handshake");
        return false;
    }

    if (enviar_paquete(fd_storage, paquete) <= 0) {
        log_error(logger, "Error enviando handshake a Storage");
        buffer_destroy(paquete->buffer);
        return false;
    }
    buffer_destroy(paquete->buffer);

    t_opcode respuesta = recibir_opcode(fd_storage);
    if (respuesta != OK) {
        log_error(logger, "Handshake rechazado por Storage");
        return false;
    }
    log_info(logger, "Handshake aceptado por Storage");

    respuesta = recibir_opcode(fd_storage);
    if (respuesta != TAM_BLOQUE) {
        log_error(logger, "No se recibió TAM_BLOQUE desde Storage");
        return false;
    }

    if (recv(fd_storage, &tam_bloque, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error recibiendo tamaño de bloque");
        return false;
    }

    log_info(logger, "Tamaño de bloque recibido: %d", tam_bloque);

    return true;}


bool conectar_a_master(void) {
    log_info(logger, "Conectando a Master...");
    
    fd_master = conectar_a_servidor(config->ip_master, config->puerto_master);
    if (fd_master == -1) {
        log_error(logger, "Error conectando a Master");
        return false;
    }

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = HANDSHAKE;
    
    // Crear buffer y agregar worker_id
    uint32_t buffer_size = sizeof(uint32_t) + strlen(worker_id) + 1;
    paquete->buffer = buffer_create(buffer_size);
    buffer_add_string(paquete->buffer, strlen(worker_id) + 1, worker_id);
    
    // Enviar handshake
    int bytes = enviar_paquete(fd_master, paquete);
    
    // Limpiar
    buffer_destroy(paquete->buffer);
    free(paquete);
    
    log_info(logger, "Conectado a Master exitosamente");
    return true;
}
