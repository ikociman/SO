#include "cliente.h"

void* hilo_cliente(void* arg){
    int fd = (int)(intptr_t)arg;
    t_opcode opcode = recibir_opcode(fd);
    switch (opcode) {
        case QUERY_CONTROL:{
                // Proceso de "Decodifcacion"
                t_buffer* buffer = recibir_buffer(fd, logger, config->show_errors);
                // Dentro del deserializado se elimina buffer! Mucho muy Importante
                t_query_handshake* query_control = deserializar_query_handshake(buffer); 
                ++PID; // Incrementar en 1 el Proces ID
                log_info (logger, "## Se conecta un Query Control para ejecutar la Query <%s> con prioridad <%d> - Id asignado: <%d>. Nivel multiprocesamiento <%d>",query_control->path_query,query_control->prioridad, PID, procesadores);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, config->show_errors, logger)){
                    // Hacer lo que toque
                }else{
                    // No se pudo enviar CONFIRMACION handshake, ver que hacer
                }
            }
            break;
        case WORKER:{
                t_buffer* buffer = recibir_buffer(fd, logger, config->show_errors);
                t_worker_handshake* worker = deserializar_worker_handshake(buffer);
                ++procesadores;
                log_info (logger, "## Se conecta el Worker <%s> - Cantidad total de Workers: <%d>",worker->id,procesadores);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, config->show_errors, logger)){
                    // Hacer lo que toque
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