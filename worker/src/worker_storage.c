#include <worker.h>
#include <includes.h>
 #include <sys/ioctl.h>
bool conectar_a_storage(void) {
    log_info(logger, "Conectando a Storage...");
    
    fd_storage = conectar_a_servidor(config->ip_storage, config->puerto_storage);
    if (fd_storage == -1) {
        log_error(logger, "Error conectando a Storage");
        return false;
    }
    struct timeval timeout;
    timeout.tv_sec = 30;  // 5 segundos
    timeout.tv_usec = 0; 
    setsockopt(fd_storage, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  
    log_info(logger, "## Conexión al Storage exitosa. IP: %s, Puerto: %d", 
             config->ip_storage, config->puerto_storage);
    
    // Enviar handshake
    uint32_t id_length = strlen(worker_id) + 1;
    uint32_t buffer_size = sizeof(uint32_t) + id_length;
    
    t_buffer* buffer = buffer_create(buffer_size);
    buffer_add_string(buffer, id_length, worker_id);
    t_paquete* paquete = crear_paquete(HANDSHAKE, buffer);
    
    if (enviar_paquete(fd_storage, paquete) <= 0) {
        log_error(logger, "Error enviando handshake a Storage");
        eliminar_paquete(paquete);
        return false;
    }
    eliminar_paquete(paquete);
    
    // Esperar confirmación
    t_opcode respuesta = recibir_opcode(fd_storage);
    if (respuesta != OK) {
        log_error(logger, "Handshake rechazado por Storage");
        return false;
    }
    log_info(logger, "Handshake aceptado por Storage");
    
    // Recibir tamaño de bloque
    respuesta = recibir_opcode(fd_storage);
    if(respuesta != TAM_BLOQUE) {
        log_error(logger, "No se recibió TAM_BLOQUE desde Storage");
        return false;
    }
    
    t_buffer* buffer_tam = recibir_buffer(fd_storage, logger, true);
    tam_bloque = buffer_read_int(buffer_tam);
    buffer_destroy(buffer_tam);
    
    log_info(logger, "Tamaño de bloque recibido: %d", tam_bloque);
    
    return true;
}

void desconectar_de_storage(void) {
    if (fd_storage != -1) {
        log_info(logger, "Desconectando de Storage...");
        close(fd_storage);
        fd_storage = -1;
    }
}

