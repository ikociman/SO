#include "query_interpreter.h"
#include "worker.h"
#include "serializar_storage.h"
#include "worker_memoria.h"

extern int tam_bloque; // Tamanioo de bloque recibido de Storage
extern t_query_activa query_actual;

void ejecutar_query(int query_id, char* path_query, int pc_inicial) {
    log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_id, path_query);
    
    t_query_context* contexto = malloc(sizeof(t_query_context));
    contexto->query_id = query_id;
    contexto->path_query = string_duplicate(path_query);
    contexto->program_counter = pc_inicial;
    contexto->query_terminada = false;

    char* path_completo = obtener_path_completo(path_query);
    
    contexto->query_file = fopen(path_completo, "r");
    if (!contexto->query_file) {
        log_error(logger, "Query %d: Error al abrir archivo de query: %s", query_id, path_completo);
        free(path_completo);
        free(contexto->path_query);
        free(contexto);
        return;
    }
    
    log_info(logger, "Query %d: Comenzando ejecución de query desde PC: %d", query_id, contexto->program_counter);
    
    while (!contexto->query_terminada && worker_activo) {

    pthread_mutex_lock(&query_actual.mutex);
    bool debe_parar = query_actual.parar;
    pthread_mutex_unlock(&query_actual.mutex);
    
    if (debe_parar) {
        log_info(logger, "Query %d: Detenida por desalojo del Master", contexto->query_id);
        break;  
    }
    procesar_instruccion(contexto);
    
    if (config->retardo_memoria > 0) {
        usleep(config->retardo_memoria * 1000); 
    }
    }
    pthread_mutex_lock(&query_actual.mutex);
    bool fue_desalojada = query_actual.parar;
    pthread_mutex_unlock(&query_actual.mutex);
     if (!fue_desalojada) {
    log_info(logger, "Query %d: Enviando notificación de finalización al Master", query_id);
    
        if(contexto->opcode==QUERY_FINALIZADA_ERROR){
        enviar_error(fd_master, contexto->motivo);
        }else{
        t_buffer* buffer = buffer_create(sizeof(int));
        buffer_add_int(buffer, query_id);    
        t_paquete* paquete = crear_paquete(OK, buffer);
        if (enviar_paquete(fd_master, paquete) <= 0) {
            log_error(logger, "Error enviando notificación de fin de Query %d", query_id);
        } else {
            log_info(logger, "Query %d: Notificación de finalización enviada exitosamente", query_id);
        }
        eliminar_paquete(paquete);
        }
        }else {
            log_info(logger, "Query %d: No se notifica fin al Master (fue desalojada)", query_id);
        }

        if (contexto->query_file) {
            fclose(contexto->query_file);
        }
        free(contexto->path_query);
        free(path_completo);
        free(contexto);

        marcar_query_finalizada();
    
        log_info(logger, "Query %d: Ejecución finalizada", query_id);
}

void procesar_instruccion(t_query_context* contexto) {
    char buffer[1024];
    int linea_actual = 0;
    
    rewind(contexto->query_file);
    
    // Avanzar hasta el PC actual
    while (linea_actual < contexto->program_counter && fgets(buffer, sizeof(buffer), contexto->query_file)) {
        linea_actual++;
    }
    
    if (fgets(buffer, sizeof(buffer), contexto->query_file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        
        log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", contexto->query_id, contexto->program_counter, buffer);
        
        t_instruction* instruction = parsear_instruccion(buffer);
        if (instruction) {
            ejecutar_instruccion(contexto, instruction);
            liberar_instruccion(instruction);
        } else {
            log_error(logger, "Query %d: Error parseando instrucción en PC %d: %s", contexto->query_id, contexto->program_counter, buffer);
        }
        
        contexto->program_counter++;
        
        // Actualizar PC en el tracking global
        actualizar_pc_query(contexto->program_counter);
    } else {
        log_info(logger, "Query %d: No hay mas instrucciones, terminando query", contexto->query_id); 
        contexto->query_terminada = true;
    }
}

t_instruction* parsear_instruccion(char* linea) {
    if (!linea || strlen(linea) == 0) {
        return NULL;
    }
    
    t_instruction* inst = malloc(sizeof(t_instruction));
    memset(inst, 0, sizeof(t_instruction));
    
    char* linea_copia = string_duplicate(linea);
    char** tokens = string_split(linea_copia, " ");
    
    if (!tokens || !tokens[0]) {
        free(linea_copia);
        free(inst);
        return NULL;
    }
    
    if (strcmp(tokens[0], "CREATE") == 0) {
        inst->type = INST_CREATE;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
    } else if (strcmp(tokens[0], "TRUNCATE") == 0) {
        inst->type = INST_TRUNCATE;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
        if (tokens[2]) {
            inst->tamanio = atoi(tokens[2]);
        }
    } else if (strcmp(tokens[0], "WRITE") == 0) {
        inst->type = INST_WRITE;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
        if (tokens[2]) {
            inst->direccion_base = atoi(tokens[2]);
        }
        if (tokens[3]) {
            inst->contenido = string_duplicate(tokens[3]);
            inst->tamanio_contenido = strlen(tokens[3]);
        }
    } else if (strcmp(tokens[0], "READ") == 0) {
        inst->type = INST_READ;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
        if (tokens[2]) {
            inst->direccion_base = atoi(tokens[2]);
        }
        if (tokens[3]) {
            inst->tamanio = atoi(tokens[3]);
        }
    } else if (strcmp(tokens[0], "TAG") == 0) {
        inst->type = INST_TAG;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
        if (tokens[2]) {
            parsear_file_tag(tokens[2], &inst->file_destino, &inst->tag_destino);
        }
    } else if (strcmp(tokens[0], "COMMIT") == 0) {
        inst->type = INST_COMMIT;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
    } else if (strcmp(tokens[0], "FLUSH") == 0) {
        inst->type = INST_FLUSH;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
    } else if (strcmp(tokens[0], "DELETE") == 0) {
        inst->type = INST_DELETE;
        if (tokens[1]) {
            parsear_file_tag(tokens[1], &inst->file_name, &inst->tag_name);
        }
    } else if (strcmp(tokens[0], "END") == 0) {
        inst->type = INST_END;
    } else {
        inst->type = INST_UNKNOWN;
    }
    
    string_array_destroy(tokens);
    free(linea_copia);
    
    return inst;
}

void ejecutar_instruccion(t_query_context* contexto, t_instruction* instruction) {
    switch (instruction->type) {
        case INST_CREATE:
            ejecutar_create(contexto, instruction);
            break;
        case INST_TRUNCATE:
            ejecutar_truncate(contexto, instruction);
            break;
        case INST_WRITE:
            ejecutar_write(contexto, instruction);
            break;
        case INST_READ:
            ejecutar_read(contexto, instruction);
            break;
        case INST_TAG:
            ejecutar_tag(contexto, instruction);
            break;
        case INST_COMMIT:
            ejecutar_commit(contexto, instruction);
            break;
        case INST_FLUSH:
            ejecutar_flush(contexto, instruction);
            break;
        case INST_DELETE:
            ejecutar_delete(contexto, instruction);
            break;
        case INST_END:
            ejecutar_end(contexto, instruction);
            break;
        default:
            log_error(logger, "Query %d: Instrucción desconocida en PC %d", 
                     contexto->query_id, contexto->program_counter);
            break;
    }
}

void ejecutar_create(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: CREATE", contexto->query_id);
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    // Serializar operación CREATE
    t_buffer* buffer = serializar_crear_file(contexto->query_id, inst->file_name, inst->tag_name);
    
    // Enviar al Storage
    crear_y_enviar_paquete(fd_storage, CREAR_FILE, buffer, logger);
    
    // Esperar respuesta
    printf("fd_storage: %d\n", fd_storage);
    t_opcode respuesta = recibir_opcode(fd_storage);
    printf("Respuesta CREATE: %d\n", respuesta);
   if (respuesta == QUERY_FINALIZADA_ERROR) {
    t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
    t_motivo_finalizacion motivo = buffer_read_motivo(buffer);
    buffer_destroy(buffer);
    //LUCAS ESTO CAMBIE
    log_error(logger, "Query %d: Error al crear File %s:%s - Motivo: %s", 
             contexto->query_id, inst->file_name, inst->tag_name, 
             motivo_to_string(motivo));
    
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = motivo;
    contexto->query_terminada = true;
    return;
    
    } else if (respuesta != OK) {
    log_error(logger, "Query %d: Error desconocido al crear File", contexto->query_id);
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = ERROR_DESCONOCIDO;
    contexto->query_terminada = true;
    return;
    }
    log_info(logger, "Query %d: CREATE %s:%s ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name);
}

void ejecutar_truncate(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", contexto->query_id);
    
    // Serializar opp TRUNCATE
    t_buffer* buffer = serializar_truncar_file(contexto->query_id, inst->file_name, 
                                                inst->tag_name, inst->tamanio);
    
    // Enviar al Storage
    crear_y_enviar_paquete(fd_storage, TRUNCAR_FILE, buffer, logger);

    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    // Esperar respuesta
    printf("Antes de recibir opcode TRUNCATE\n");
    t_opcode respuesta = recibir_opcode(fd_storage);
     printf("Antes de recibir despues\n");
    //LUCAS ESTO CAMBIE
    if (respuesta == QUERY_FINALIZADA_ERROR) {
    t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
    t_motivo_finalizacion motivo = buffer_read_motivo(buffer);
    buffer_destroy(buffer);
    
    log_error(logger, "Query %d: Error al truncar %s:%s - Motivo: %s", 
             contexto->query_id, inst->file_name, inst->tag_name,
             motivo_to_string(motivo));
    
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = motivo;
    contexto->query_terminada = true;
    return;
    
    } else if (respuesta != OK) {
    log_error(logger, "Query %d: Error desconocido al truncar", contexto->query_id);
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = ERROR_DESCONOCIDO;
    contexto->query_terminada = true;
    return;
    }
    
    log_info(logger, "Query %d: TRUNCATE %s:%s %d ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name, inst->tamanio);
}

void ejecutar_write(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: WRITE", contexto->query_id);

    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    //LUCAS ESTO METI
    if (inst->direccion_base < 0) {
        log_error(logger, "Query %d: Dirección base negativa en WRITE", contexto->query_id);
        contexto->opcode = QUERY_FINALIZADA_ERROR;
        contexto->motivo = ERROR_FUERA_DE_LIMITE;
        contexto->query_terminada = true;
        return;
    }
    int tamanio_contenido = inst->tamanio_contenido;
    bool resultado = escribir_memoria(contexto->query_id, inst->file_name, inst->tag_name, 
                                     inst->direccion_base, inst->contenido, tamanio_contenido);
    
    if (!resultado) {
        notificar_error_a_master(contexto->query_id, ERROR_FUERA_DE_LIMITE);
        log_error(logger, "Query %d: Error al escribir en memoria para %s:%s", contexto->query_id, inst->file_name, inst->tag_name);
        contexto->query_terminada = true;
        return;
    }
    
    log_info(logger, "Query %d: WRITE %s:%s %d ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name, inst->direccion_base);
}

void ejecutar_read(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: READ", contexto->query_id);

    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    // Leer de memoria usando el sistema de memoria
    char* contenido = malloc(inst->tamanio + 1);
    bool resultado = leer_memoria(contexto->query_id, inst->file_name, inst->tag_name,
                                  inst->direccion_base, contenido, inst->tamanio);
    
    if (!resultado) {
        log_error(logger, "Query %d: Error al leer de memoria para %s:%s", 
                 contexto->query_id, inst->file_name, inst->tag_name);
        free(contenido);
        contexto->query_terminada = true;
        return;
    }
    
    contenido[inst->tamanio] = '\0'; // Asegurar null-termination
    
    // Enviar lectura al Master
    enviar_lectura_a_master(contexto->query_id, inst->file_name, inst->tag_name, contenido);
    
    free(contenido);
    
    log_info(logger, "Query %d: READ %s:%s %d %d ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name, 
             inst->direccion_base, inst->tamanio);
}

void ejecutar_tag(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: TAG", contexto->query_id);
    
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);

    // Serializar opp TAG
    t_buffer* buffer = serializar_tag_file(contexto->query_id, inst->file_name, inst->tag_name,
                                           inst->file_destino, inst->tag_destino);
    
    // Enviar al Storage
    crear_y_enviar_paquete(fd_storage, TAG_FILE, buffer, logger);
        log_debug(logger, "Query %d: Esperando respuesta de Storage...", 
              contexto->query_id);
    // Esperar respuesta
    t_opcode respuesta = recibir_opcode(fd_storage);
    printf("Respuesta TAG: %d\n", respuesta);

    //LUCAS CAMBIE ESTO
    if (respuesta == QUERY_FINALIZADA_ERROR) {
    t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
    t_motivo_finalizacion motivo = buffer_read_motivo(buffer);
    buffer_destroy(buffer);
    
    log_error(logger, "Query %d: Error al crear TAG %s:%s desde %s:%s - Motivo: %s", 
             contexto->query_id, inst->file_destino, inst->tag_destino,
             inst->file_name, inst->tag_name, motivo_to_string(motivo));
    
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = motivo;  
    contexto->query_terminada = true;
    return;
    
    } else if (respuesta != OK) {
    // Por si recibe otro opcode inesperado
    log_error(logger, "Query %d: Error desconocido al crear TAG", contexto->query_id);
    contexto->opcode = QUERY_FINALIZADA_ERROR;
    contexto->motivo = ERROR_DESCONOCIDO;
    contexto->query_terminada = true;
    return;
    }
    
    log_info(logger, "Query %d: TAG %s:%s %s:%s ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name,
             inst->file_destino, inst->tag_destino);
}

void ejecutar_commit(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - InstrucciÃ³n realizada: COMMIT", contexto->query_id);    
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);

    
    // Antes de COMMIT, ejecutar flush
    t_instruction flush_inst;
    flush_inst.type = INST_FLUSH;
    flush_inst.file_name = inst->file_name;
    flush_inst.tag_name = inst->tag_name;
    ejecutar_flush(contexto, &flush_inst);
    
    if (contexto->query_terminada) {
        return; // Si flush fallo, no continuar
    }
    
    // Serializar opp COMMIT
    t_buffer* buffer = serializar_commit_tag(contexto->query_id, inst->file_name, inst->tag_name);
    
    log_info(logger, "Query %d: Enviando COMMIT_TAG a Storage para %s:%s (fd_storage=%d)", 
             contexto->query_id, inst->file_name, inst->tag_name, fd_storage);
    
    // Enviar al Storage
    crear_y_enviar_paquete(fd_storage, COMMIT_TAG, buffer, logger);
    
    log_info(logger, "Query %d: COMMIT_TAG enviado, esperando respuesta...", contexto->query_id);
    
    // Esperar respuesta
    t_opcode respuesta = recibir_opcode(fd_storage);
    printf("Respuesta COMMIT: %d\n", respuesta);
    fflush(stdout);  // Forzar impresión inmediata

    if(respuesta==QUERY_FINALIZADA_ERROR){
        log_error(logger, "Query %d: Error al hacer COMMIT de %s:%s", 
                 contexto->query_id, inst->file_name, inst->tag_name);        
        contexto->opcode = respuesta;
        t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
        t_motivo_finalizacion motivo =buffer_read_motivo(buffer);        
        contexto->motivo=motivo;
        contexto->query_terminada = true;
        buffer_destroy(buffer);
        return;
    }else if (respuesta == ERROR) {
        // ERROR puede ser: timeout, desconexión de Storage, o Storage envió ERROR
        log_error(logger, "Query %d: No se recibió respuesta válida de Storage al hacer COMMIT de %s:%s (posible timeout o desconexión)", 
                 contexto->query_id, inst->file_name, inst->tag_name);
        contexto->opcode = QUERY_FINALIZADA_ERROR;
        contexto->motivo = ERROR_DESCONOCIDO;
        contexto->query_terminada = true;
        return;
    }else if (respuesta != OK) {
        log_error(logger, "Query %d: Respuesta inesperada (%d) al hacer COMMIT de %s:%s", 
                 contexto->query_id, respuesta, inst->file_name, inst->tag_name);
        contexto->opcode = QUERY_FINALIZADA_ERROR;
        contexto->motivo = ERROR_DESCONOCIDO;
        contexto->query_terminada = true;
        return;
    }
    
    log_info(logger, "Query %d: COMMIT %s:%s ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name);
}

void ejecutar_flush(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", contexto->query_id);
    
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);

    // Hacer flush de las páginas modificadas del File:Tag
    bool resultado = flush_file_tag(contexto->query_id, inst->file_name, inst->tag_name);
    
    if (!resultado) {
        log_error(logger, "Query %d: Error al hacer flush de %s:%s", 
                 contexto->query_id, inst->file_name, inst->tag_name);
        contexto->query_terminada = true;
        return;
    }
    
    log_info(logger, "Query %d: FLUSH %s:%s ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name);
}

void ejecutar_delete(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: DELETE", contexto->query_id);

    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    // Serializar opp DELETE
    t_buffer* buffer = serializar_delete_tag(contexto->query_id, inst->file_name, inst->tag_name);
    
    // Enviar al Storage
    crear_y_enviar_paquete(fd_storage, ELIMINAR_TAG, buffer, logger);
    t_opcode respuesta = recibir_opcode(fd_storage);
    printf("Respuesta DELETE: %d\n", respuesta);
    // Esperar respuesta
    if (respuesta == QUERY_FINALIZADA_ERROR) {
        t_buffer* buffer = recibir_buffer(fd_storage, logger, true);
        t_motivo_finalizacion motivo = buffer_read_motivo(buffer);
        buffer_destroy(buffer);
        
        log_error(logger, "Query %d: Error al eliminar %s:%s - Motivo: %s", 
                 contexto->query_id, inst->file_name, inst->tag_name,
                 motivo_to_string(motivo));
        
        contexto->opcode = QUERY_FINALIZADA_ERROR;
        contexto->motivo = motivo;
        contexto->query_terminada = true;
        return;
    } else if (respuesta != OK) {
        log_error(logger, "Query %d: Respuesta inesperada (%d) al eliminar %s:%s", 
                 contexto->query_id, respuesta, inst->file_name, inst->tag_name);
        contexto->opcode = QUERY_FINALIZADA_ERROR;
        contexto->motivo = ERROR_DESCONOCIDO;
        contexto->query_terminada = true;
        return;
    }
    
    log_info(logger, "Query %d: DELETE %s:%s ejecutado correctamente", 
             contexto->query_id, inst->file_name, inst->tag_name);
}

void ejecutar_end(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: END", contexto->query_id);
    
    pthread_mutex_lock(&query_actual.mutex);
    if (query_actual.parar) {
        pthread_mutex_unlock(&query_actual.mutex);
        contexto->query_terminada = true;
        return;
    }
    pthread_mutex_unlock(&query_actual.mutex);
    
    contexto->query_terminada = true;
    
    log_info(logger, "Query %d: Finalizando query", contexto->query_id);
}

char* obtener_path_completo(char* nombre_query) {
    char* path_completo = malloc(strlen(config->path_queries) + strlen(nombre_query) + 2);
    sprintf(path_completo, "%s/%s", config->path_queries, nombre_query);
    return path_completo;
}

void parsear_file_tag(char* file_tag, char** file_name, char** tag_name) {
    if (!file_tag) {
        *file_name = NULL;
        *tag_name = NULL;
        return;
    }
    
    char* file_tag_copy = string_duplicate(file_tag);
    char* colon_pos = strchr(file_tag_copy, ':');
    
    if (colon_pos) {
        *colon_pos = '\0';  
        *file_name = string_duplicate(file_tag_copy);
        *tag_name = string_duplicate(colon_pos + 1);
    } else {
        *file_name = string_duplicate(file_tag_copy);
        *tag_name = NULL;
    }
    
    free(file_tag_copy);
}

void liberar_instruccion(t_instruction* instruction) {
    if (instruction) {
        if (instruction->file_name) free(instruction->file_name);
        if (instruction->tag_name) free(instruction->tag_name);
        if (instruction->contenido) free(instruction->contenido);
        if (instruction->file_destino) free(instruction->file_destino);
        if (instruction->tag_destino) free(instruction->tag_destino);
        free(instruction);
    }
}

void* ejecutar_query_hilo(void* args) {
    t_query_params* params = (t_query_params*)args;
    
    log_info(logger, "Iniciando ejecución de Query %d en hilo separado", params->query_id);
    
    ejecutar_query(params->query_id, params->path_query, params->program_counter);
    
    //notificar_fin_query(params->query_id);
    
    free(params->path_query);
    free(params);
    
    return NULL;
}

void notificar_fin_query(int query_id) {
    log_info(logger, "Query %d: Enviando notificación de finalización al Master", query_id);
    
    t_buffer* buffer = buffer_create(sizeof(int));
    buffer_add_int(buffer, query_id);
    
    t_paquete* paquete = crear_paquete(OK, buffer);
    
    if (enviar_paquete(fd_master, paquete) <= 0) {
        log_error(logger, "Error enviando notificación de fin de Query %d", query_id);
    } else {
        log_info(logger, "Query %d: Notificación de finalización enviada exitosamente", query_id);
    }
    
    eliminar_paquete(paquete);
}

void enviar_lectura_a_master(int query_id, char* file_name, char* tag_name, char* contenido) {
    log_info(logger, "Query %d: Enviando lectura al Master - File: %s:%s, Contenido: %s", 
             query_id, file_name ? file_name : "NULL", tag_name ? tag_name : "NULL", contenido);
    
    int buffer_size = sizeof(int) + // query_id
                      sizeof(uint32_t) + strlen(file_name ? file_name : "") + 1 +
                      sizeof(uint32_t) + strlen(tag_name ? tag_name : "") + 1 +
                      sizeof(uint32_t) + strlen(contenido) + 1;
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, strlen(file_name ? file_name : "") + 1, file_name ? file_name : "");
    buffer_add_string(buffer, strlen(tag_name ? tag_name : "") + 1, tag_name ? tag_name : "");
    buffer_add_string(buffer, strlen(contenido) + 1, contenido);
    
    t_paquete* paquete = crear_paquete(LECTURA_BLOQUE, buffer);
    
    if (enviar_paquete(fd_master, paquete) <= 0) {
        log_error(logger, "Error enviando lectura de Query %d al Master", query_id);
    }
    
    eliminar_paquete(paquete);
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

void notificar_error_a_master(int query_id, t_motivo_finalizacion motivo) {
    log_info(logger, "Query %d: Enviando error al Master - Motivo: %s", 
             query_id, motivo_to_string(motivo));

    enviar_error(fd_master, motivo);
    
    /*
    uint32_t buffer_size = sizeof(int) + sizeof(t_motivo_finalizacion);
    t_buffer* buffer = buffer_create(buffer_size);
    
    buffer_add_int(buffer, query_id);
    buffer_add_motivo(buffer, motivo);
    
    crear_y_enviar_paquete(fd_master, QUERY_FINALIZADA_ERROR, buffer, logger);
    */
}