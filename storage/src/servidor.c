#include "servidor.h"

void* hilo_escucha(void* arg){
    log_debug(logger, "hilo escucha");
    int fd = (int)(intptr_t) arg;
    bool run = true;
    log_debug(logger, "esperando while");
    while(run){
        log_debug(logger, "esperando cliente");
        int fd_cliente = obtener_fd_cliente(fd);
        pthread_t cliente;
        if (pthread_create(&cliente, NULL, hilo_cliente, (void*)(intptr_t)fd_cliente) != 0){
            detener_ejecucion("Fallo la creacion del hilo de escuchas hilo_escucha()");
        }
    }
    return NULL;
}


void* hilo_cliente(void* arg){
    int fd = (int)(intptr_t)arg;
    log_debug(logger, "esperando opcode");
    t_opcode opcode = recibir_opcode(fd);
    switch (opcode) {
        case HANDSHAKE:{
            t_buffer* buffer = recibir_buffer(fd, logger, true);
            t_worker_handshake* worker = deserializar_worker_handshake(buffer);

            log_debug(logger, "EL ID DEL WORKERS ES: %s", worker->id);

            ++procesadores;

            log_info(logger, "## Se conecta el Worker <%s> - Cantidad total de Workers: <%d>", worker->id, procesadores);
            
            int bytes_enviados = responder_ok(fd);
            if(verifiacion_envio(bytes_enviados, fd, true, logger)){
                if(enviar_tamanio_bloque(fd)) log_debug(logger, "tamaño de bloque enviado");
            } else {
                // No se pudo enviar CONFIRMACION handshake
                log_error(logger, "No se pudo enviar confirmación de handshake al worker %s", worker->id);
                free(worker->id);
                free(worker);
                --procesadores;
                close(fd);
                return NULL;
            }
            
            // Después del handshake, procesar operaciones en este hilo para este worker
            log_debug(logger, "Llamando a parsear_operacion para worker %s (fd=%d)", worker->id, fd);
            parsear_operacion(worker, fd);
            log_debug(logger, "parsear_operacion retornó para worker %s (fd=%d)", worker->id, fd);
            
            --procesadores;
            log_info(logger, "## Se desconecta el Worker <%s> - Cantidad total de Workers: <%d>", worker->id, procesadores);
            free(worker->id);
            free(worker);
            close(fd);
        }
        break;
        default:{
            log_warning(logger, "Opcode desconocido recibido: %d", opcode);
            responder_error(fd);  
            close(fd); 
        }    
    }
    return NULL;
}

int enviar_tamanio_bloque(int fd){
    u_int32_t buffer_size = sizeof(int);

    t_buffer* buffer = buffer_create(buffer_size);

    buffer_add_int(buffer, tamanio_bloque);

    crear_y_enviar_paquete(fd, TAM_BLOQUE, buffer, logger);

    log_debug(logger, "tamanio de bloque: %d enviado", tamanio_bloque);

    // Actualmente usamos crear_y_enviar_paquete que maneja el envio y la
    // destrucción del buffer internamente. Consideramos exitoso el envío
    // si no se produjo un error detectado previamente. Devolvemos 1 para
    // indicar éxito.
    return 1;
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
