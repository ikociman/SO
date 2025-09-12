

#include <worker.h>
int fd_master,fd_storage;
char* worker_id;

bool conectar_a_storage(void) {
    log_info(logger, "Conectando a Storage...");

    fd_storage = conectar_a_servidor(config->ip_storage, config->puerto_storage);
    if (fd_storage == -1) {
        log_error(logger, "Error conectando a Storage");
        return false;
    }

    log_info(logger, "Conectado a Storage exitosamente");

    t_buffer* buffer = buffer_create(0);
    buffer_add_string(buffer, strlen(worker_id) + 1, worker_id);

    t_paquete* paquete = crear_paquete(HANDSHAKE, buffer);

    if (enviar_paquete(fd_storage,paquete) <= 0) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = HANDSHAKE;
    if (!paquete) {
        log_error(logger, "Error creando paquete de handshake");
        return false;
    }
    buffer_add_string(paquete->buffer, strlen(worker_id) + 1, worker_id);
    if (enviar_paquete(fd_storage,paquete ) <= 0) {
        log_error(logger, "Error enviando handshake a Storage");
        return false;
    }
    t_opcode respuesta = recibir_opcode(fd_storage);
    if (respuesta != OK) {
        log_error(logger, "Handshake rechazado por Storage");
        return false;
    }
    log_info(logger, "Handshake aceptado por Storage");
    t_buffer *buffer = recibir_buffer(fd_storage,logger,false);
    int tam_bloque = buffer_read_int(buffer);


    log_info(logger, "Tamanio de bloque recibido: %d", tam_bloque);
    log_info(logger, "Tamanio de bloque recibido: %d", tam_bloque);

    return true;
}
}





bool conectar_a_master(void) {
    log_info(logger, "Conectando a Master...");
    
    fd_master = conectar_a_servidor(config->ip_master, config->puerto_master);
    if (fd_master == -1) {
        log_error(logger, "Error conectando a Master");
        return false;
    }

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    paquete->codigo_operacion = WORKER;

    paquete->codigo_operacion = WORKER;
    
    // Crear buffer y agregar worker_id
    uint32_t buffer_size = sizeof(uint32_t) + strlen(worker_id) + 1;
    paquete->buffer = buffer_create(buffer_size);
    buffer_add_string(paquete->buffer, strlen(worker_id) + 1, worker_id);
    
    // Enviar handshake
    int bytes = enviar_paquete(fd_master,paquete);
   // Recibir OPCODE
    t_opcode respuesta = recibir_opcode(fd_master);
    if (respuesta != OK) {
    log_error(logger, "Error en el handshake");
    return false;
    }
    // Limpiar
    buffer_destroy(paquete->buffer);
    log_info(logger, "Conectado a Master exitosamente");
    return true;
}

//Nueva funcion no se si va a quedar
t_paquete* crear_paquete_vacio(t_opcode opcode) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = opcode;
    paquete->buffer = buffer_create(0); // buffer vacio
    return paquete;
}

