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
                ++procesadores;
                log_info (logger, "## Se conecta el Worker <%s> - Cantidad total de Workers: <%d>",worker->id,procesadores);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, true, logger)){
                    if(enviar_tamanio_bloque(fd)) log_debug(logger, "tamaño de bloque enviado");
                }else{
                    // No se pudo enviar CONFIRMACION handshake, ver que hacer
                }
        }
        break;
        default:{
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

    log_debug(logger, "tamaño de bloque: %d enviado", tamanio_bloque);
    /*
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = TAM_BLOQUE;
    paquete->buffer = buffer;

    int bytes_enviados = enviar_paquete(paquete, fd);
    if (!verifiacion_envio(bytes_enviados, fd, true, logger)) {
        buffer_destroy(buffer);
        free(paquete);
        return 0;
    } else {
        buffer_destroy(buffer);
        free(paquete);
        return 1;
    }*/
}