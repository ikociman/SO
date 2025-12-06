#include <worker.h>
#include <includes.h>
#include "query_interpreter.h"
#include "worker_memoria.h"

t_query_activa query_actual = {
    .en_ejecucion = false,
    .query_id = -1,
    .pc_actual = 0,
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .parar = false  
};

bool conectar_a_master(void) {
    log_info(logger, "Conectando a Master...");
    
    fd_master = conectar_a_servidor(config->ip_master, config->puerto_master);
    if (fd_master == -1) {
        log_error(logger, "Error conectando a Master");
        return false;
    }

    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %d", 
             config->ip_master, config->puerto_master);
    
    // Enviar identificación de Worker
    uint32_t id_length = strlen(worker_id) + 1;
    uint32_t buffer_size = sizeof(uint32_t) + id_length;
    
    t_buffer* buffer = buffer_create(buffer_size);
    buffer_add_string(buffer, id_length, worker_id);
    
    t_paquete* paquete = crear_paquete(WORKER, buffer);
    
    if (enviar_paquete(fd_master, paquete) <= 0) {
        log_error(logger, "Error enviando identificación a Master");
        eliminar_paquete(paquete);
        return false;
    }
    
    eliminar_paquete(paquete);
    
    // Esperar confirmación
    t_opcode respuesta = recibir_opcode(fd_master);
    if (respuesta != OK) {
        log_error(logger, "Master rechaza la conexión");
        return false;
    }
    
    log_info(logger, "## Se conecta el Worker %s", worker_id);
    
    return true;
}

void atender_master(void) {
    log_info(logger, "Worker %s: Esperando instrucciones del Master", worker_id);
    
    while (worker_activo) {
        t_opcode opcode = recibir_opcode(fd_master);
        
        if (opcode == ERROR || opcode == -1) {
            log_info(logger, "Master se desconecta");
            worker_activo = false;
            break;
        }
        
        switch (opcode) {
            //LUCAS ESTO CAMBIE ENTERO
            case DISPATCH: {
            // Recibir contexto de ejecución (query_id, path_query, PC)
            t_buffer* buffer = recibir_buffer(fd_master, logger, true);
            int query_id = buffer_read_int(buffer);
            uint32_t path_length;
            char* path_query = buffer_read_string(buffer, &path_length);
            int program_counter = buffer_read_int(buffer);
    
            buffer_destroy(buffer);
    
            log_info(logger, "## Query %d: Recibida para ejecución desde PC: %d", 
                    query_id, program_counter);
    
    
            pthread_mutex_lock(&query_actual.mutex);
            if (query_actual.en_ejecucion) {
                log_warning(logger, "Llegó nuevo DISPATCH pero hay query anterior ejecutándose. Esperando...");
                pthread_t hilo_anterior = query_actual.hilo;
                pthread_mutex_unlock(&query_actual.mutex);
                pthread_join(hilo_anterior, NULL);
                pthread_mutex_lock(&query_actual.mutex);
                log_info(logger, "Thread anterior terminó. Procediendo con nueva query.");
            }
    
    
            query_actual.en_ejecucion = true;
            query_actual.query_id = query_id;
            query_actual.pc_actual = program_counter;
            query_actual.parar = false;
            pthread_mutex_unlock(&query_actual.mutex);
    
            t_query_params* params = malloc(sizeof(t_query_params));
            params->query_id = query_id;
            params->path_query = path_query;
            params->program_counter = program_counter;
    
            // Ejecutar query en hilo separado (SIN detach para poder hacer join)
            if (pthread_create(&query_actual.hilo, NULL, ejecutar_query_hilo, params) != 0) {
                log_error(logger, "Error creando hilo para Query %d", query_id);
                free(path_query);
                free(params);
        
                pthread_mutex_lock(&query_actual.mutex);
                query_actual.en_ejecucion = false;
                query_actual.parar = false;
                pthread_mutex_unlock(&query_actual.mutex);
        
            
            responder_error(fd_master);
            break;}
            // NO hacer pthread_detach - necesitamos poder hacer join
    
                break;
            }
            //LUCAS ESTO CAMBIE CASI ENTERO
            case DESALOJO: {
                log_debug(logger, "## Recibida solicitud de DESALOJO del Master");
                
                pthread_mutex_lock(&query_actual.mutex);
                
                if (!query_actual.en_ejecucion) {
                    log_warning(logger, "No hay query en ejecución para desalojar");
                    pthread_mutex_unlock(&query_actual.mutex);
                    break;
                }
                
                int query_id_desalojar = query_actual.query_id;
                pthread_t hilo_a_esperar = query_actual.hilo;
                
                // Señalizar al hilo que debe parar
                query_actual.parar = true;
                
                // ← NO MARQUES en_ejecucion = false ACÁ
                
                pthread_mutex_unlock(&query_actual.mutex);
                
                // Esperar a que el hilo REALMENTE termine
                log_debug(logger, "Esperando que Query %d termine...", query_id_desalojar);
                pthread_join(hilo_a_esperar, NULL);
                log_debug(logger, "Query %d terminó correctamente", query_id_desalojar);
                
                // AHORA SÍ: leer PC final, hacer flush y marcar como no en ejecución
                pthread_mutex_lock(&query_actual.mutex);
                int pc_final = query_actual.pc_actual;
                
                flush_todas_las_paginas_modificadas(query_id_desalojar);
                
                // Recién ahora marcamos como no en ejecución
                query_actual.en_ejecucion = false;
                query_actual.parar = false;  // Resetear la flag
                
                pthread_mutex_unlock(&query_actual.mutex);
                
                // Enviar contexto al Master
                t_buffer* resp_buffer = buffer_create(sizeof(int) * 2);
                buffer_add_int(resp_buffer, query_id_desalojar);
                buffer_add_int(resp_buffer, pc_final);
                
                crear_y_enviar_paquete(fd_master, OK, resp_buffer, logger);
                
                log_info(logger, "Query %d: Desalojada correctamente (PC: %d)", 
                        query_id_desalojar, pc_final);
                break;
            }
            default:
                log_warning(logger, "Opcode desconocido recibido del Master: %d", opcode);
                break;
        }
    }
    
    log_info(logger, "Worker %s: Finalizando atención al Master", worker_id);
}

void desconectar_de_master(void) {
    if (fd_master != -1) {
        log_info(logger, "Desconectando de Master...");
        close(fd_master);
        fd_master = -1;
    }
}

void actualizar_pc_query(int nuevo_pc) {
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.en_ejecucion) {
        query_actual.pc_actual = nuevo_pc;
    }
    pthread_mutex_unlock(&query_actual.mutex);
}

void marcar_query_finalizada(void) {
    pthread_mutex_lock(&query_actual.mutex);
    query_actual.en_ejecucion = false;
    query_actual.query_id = -1;
    query_actual.pc_actual = 0;
    query_actual.parar = false;  // ← Resetear también esta flag
    pthread_mutex_unlock(&query_actual.mutex);
}