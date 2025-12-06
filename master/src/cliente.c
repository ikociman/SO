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
                    free_t_handshake(query_control);
                    agregar_a_ready(pcb);
                    bool escucha_cliente=true;
                    while(escucha_cliente){
                        t_opcode opcode = recibir_opcode(fd);
                        if(opcode==ERROR){
                            // Se desconecto el Query Control
                            escucha_cliente=false;
                            if(pcb != NULL && !pcb->query_finalizada){
                                if(pcb->estado==ESTADO_READY){
                                    // Pasar query a exit
                                    log_info (logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d",pcb->query_id,pcb->prioridad, list_size(workers));
                                    mover_entre_colas(ESTADO_READY, ESTADO_EXIT, pcb->query_id);
                                    sem_post(&planificar); 
                                }else if(pcb->estado!=ESTADO_EXIT){
                                    // Desalojar de worker y luego pasar a exit
                                    desalojar_proceso(pcb, true);
                                }
                            }
                        }else{
                            log_error(logger, "ACA PASO ALGO PARANORMAL LOKITA!");
                            // Aca esta todo bien, por ahora no hay que hacer narnja
                        }
                    }
                }else{
                    free_t_handshake(query_control);
                    // No se pudo enviar CONFIRMACION handshake, ver que hacer, implementado como medida de segutridad
                }
            }
            break;
        case WORKER:{
                t_buffer* buffer = recibir_buffer(fd, logger, config->show_errors);
                t_worker_handshake* worker = deserializar_worker_handshake(buffer);
                int bytes_enviados = responder_ok(fd);
                if(verifiacion_envio(bytes_enviados, fd, config->show_errors, logger)){
                    t_worker *worker_struct = nuevo_worker(worker, fd);
                    free_t_worker_handshake(worker);
                    int worker_count = agregar_worker(worker_struct);
                    log_info (logger, "## Se conecta el Worker %s - Cantidad total de Workers: %d",worker_struct->id,worker_count);
                    sem_post(&planificar);
                    bool esperar_semaforos=true;

                    // Esto seguro funciona con fifo, debo probar el resto
                    while(esperar_semaforos){
                        sem_wait(&(worker_struct->asignado));
                        if(worker_struct->pid_asociado != -1){
                            t_pcb* pcb = buscar_pcb_por_pid(ESTADO_EXEC, worker_struct->pid_asociado);
                            if(pcb==NULL){
                                log_error(logger, "## No se encontro PCB a ejecutar, revisar worker.c en hilo de cliente");
                            }else{
                                t_buffer* buffer = contexto_dispatch(pcb->query_id, pcb->path_query, pcb->program_counter);
                                crear_y_enviar_paquete(fd, DISPATCH, buffer, logger);
                                log_info (logger, "## Se envía la Query %d (%d) al Worker %s",pcb->query_id,pcb->prioridad, worker_struct->id);
                                bool escucha_cliente=true;
                                while(escucha_cliente){
                                    t_opcode opcode = recibir_opcode(fd);
                                    if(opcode==QUERY_FINALIZADA_ERROR){
                                        escucha_cliente = false;
                                        t_motivo_finalizacion motivo = get_contexto_error(fd);
                                        enviar_error(pcb->socket_query_control, motivo);
                                        log_info (logger, "## Se terminó la Query %d en el Worker %s",pcb->query_id,worker_struct->id);
                                        liberar_worker(worker_struct);
                                    }else if(opcode==OK){
                                        // Implica que la query termino ya sea por desalojo de query caida o por fin de query.
                                        escucha_cliente = false;
                                        if(pcb->query_control_desconectada){
                                            // REPLANIFICAR 
                                            // Desalojo por query control desconectada
                                            t_buffer* buffer = recibir_buffer(fd, logger, true);
                                            buffer_read_int(buffer);
                                            pcb->program_counter = buffer_read_int(buffer);
                                            //log_info (logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d",pcb->query_id,pcb->prioridad, list_size(workers));           
                                            log_info (logger, "## Se desaloja la Query %d (%d) del Worker %s - Motivo: DESCONEXION",pcb->query_id,pcb->prioridad,worker_struct->id);
                                            mover_entre_colas(ESTADO_EXEC, ESTADO_EXIT, pcb->query_id);
                                            buffer_destroy(buffer);
                                            liberar_worker(worker_struct);
                                        }else if(pcb->solicitud_desalojo){
                                            // Desalojo por prioridad
                                            t_buffer* buffer = recibir_buffer(fd, logger, true);
                                            buffer_read_int(buffer);
                                            pcb->program_counter = buffer_read_int(buffer);                                            
                                            log_info (logger, "## Se desaloja la Query %d (%d) del Worker %s - Motivo: PRIORIDAD",pcb->query_id,pcb->prioridad,worker_struct->id);
                                            buffer_destroy(buffer);
                                            pthread_mutex_unlock(&desalojo);
                                        }else{
                                            // REPLANIFICAR                                        
                                            t_buffer* buffer = recibir_buffer(fd, logger, true);
                                            int query_id = buffer_read_int(buffer);
                                            log_info (logger, "## Se terminó la Query %d en el Worker %s",query_id,worker_struct->id);
                                            pcb->query_finalizada = true;                                         
                                            enviar_opcode(pcb->socket_query_control, QUERY_FINALIZADA_SUCCESS);
                                            mover_entre_colas(ESTADO_EXEC, ESTADO_EXIT, pcb->query_id);
                                            buffer_destroy(buffer);
                                            liberar_worker(worker_struct);
                                        }                                                                                          
                                    }else if(opcode==LECTURA_BLOQUE){
                                        // Retransmision de lectura a query control
                                        t_read* lectura=get_contexto_read(fd);
                                        t_buffer* buffer = crear_contexto_read(lectura);
                                        if(crear_y_enviar_paquete_response(pcb->socket_query_control, LECTURA, buffer, logger)){
                                            liberar_lectura(lectura);
                                            log_info (logger, "## Se envía un mensaje de lectura de la Query %d en el Worker %s al Query Control",pcb->query_id,worker_struct->id);   
                                        }else{
                                            liberar_lectura(lectura);
                                        }
                                    }else{
                                        // Se desconecta el worker
                                        escucha_cliente=false;
                                        esperar_semaforos=false;
                                        log_info(logger, "## Se desconecta el Worker %s - Se finaliza la Query %d - Cantidad total de Workers: %d", worker_struct->id, pcb->query_id, (list_size(workers) - 1));
                                        remover_worker(worker_struct);
                                        enviar_error(pcb->socket_query_control, ERROR_DESCONEXION_WORKER);
                                        mover_entre_colas(ESTADO_EXEC, ESTADO_EXIT, pcb->query_id);
                                    }
                                }
                            }
                        }
                    }
                }else{
                    free_t_worker_handshake(worker);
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