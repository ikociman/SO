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
                int qid = incrementar_pid(); // Obtengo el Query ID
                int multiprocesamiento = cantidad_de_workers();
                log_info (logger, "## Se conecta un Query Control para ejecutar la Query %s con prioridad %d - Id asignado: %d. Nivel multiprocesamiento %d",query_control->path_query,query_control->prioridad, qid, multiprocesamiento);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, config->show_errors, logger)){
                    t_pcb *pcb = nuevo_pcb(query_control, qid, fd);
                    agregar_a_ready(pcb);
                    bool escucha_cliente=true;
                    while(escucha_cliente){
                        t_opcode opcode = recibir_opcode(fd);
                        if(opcode==ERROR){
                            // cliente desconectado
                            escucha_cliente=false;
                        }else{
                            //
                        }
                    }
                }else{
                    // No se pudo enviar CONFIRMACION handshake, ver que hacer
                }
            }
            break;
        case WORKER:{
                t_buffer* buffer = recibir_buffer(fd, logger, config->show_errors);
                t_worker_handshake* worker = deserializar_worker_handshake(buffer);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, config->show_errors, logger)){
                    t_worker *worker_struct = nuevo_worker(worker, fd);
                    int worker_count = agregar_worker(worker_struct);
                    log_info (logger, "## Se conecta el Worker %s - Cantidad total de Workers: %d",worker->id,worker_count);
                    replanificar();
                    bool esperar_semaforos=true;

                    // Esto seguro funciona con fifo, debo probar el resto
                    while(esperar_semaforos){
                        sem_wait(&(worker_struct->asignado));
                        t_pcb* pcb = buscar_pcb_por_pid(ESTADO_EXEC, worker_struct->pid_asociado);
                        if(pcb==NULL){
                            log_error(logger, "## No se encontro PCB a ejecutar, revisar worker.c en hilo de cliente");
                        }else{
                            t_buffer* buffer = contexto_dispatch(pcb->query_id, pcb->path_query, pcb->program_counter);
                            crear_y_enviar_paquete(fd, DISPATCH, buffer, logger);
                            bool escucha_cliente=true;
                            while(escucha_cliente){
                                t_opcode opcode = recibir_opcode(fd);
                                if(opcode==OK){
                                    t_buffer* buffer = recibir_buffer(fd, logger, true);
                                    int query_id = buffer_read_int(buffer);
                                    log_info (logger, "## OPCODE: %d",query_id);                                                                         
                                }else if(opcode==RESPUESTA_LECTURA){
                                    // escucha_cliente=false;
                                    // ACA terminamos las querys
                                    // Toca
                                }else{
                                    // Se desconecta el worker
                                    escucha_cliente=false;
                                    esperar_semaforos=false;
                                    log_info(logger, "## Se desconecta el Worker %s - Se finaliza la Query %d - Cantidad total de Workers: %d", worker_struct->id, pcb->query_id, (list_size(workers) - 1));
                                    remover_worker(worker_struct);
                                    mover_entre_colas(ESTADO_EXEC, ESTADO_EXIT, pcb->query_id);
                                }
                            }
                        }
                    }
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