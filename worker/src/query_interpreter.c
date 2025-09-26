#include "query_interpreter.h"
#include "worker.h"

void ejecutar_query(int query_id, char* path_query) {
    log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_id, path_query);
    
    t_query_context* contexto = malloc(sizeof(t_query_context));
    contexto->query_id = query_id;
    contexto->path_query = string_duplicate(path_query);
    contexto->program_counter = 0;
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
        procesar_instruccion(contexto);
        
        // No se si deberia simular retraso
        if (config->retardo_memoria > 0) {
            usleep(config->retardo_memoria * 1000); 
        }
    }
    
    // Frees
    if (contexto->query_file) {
        fclose(contexto->query_file);
    }
    free(contexto->path_query);
    free(path_completo);
    free(contexto);
    
    log_info(logger, "Query %d: Ejecución finalizada", query_id);
}

void procesar_instruccion(t_query_context* contexto) {
    char buffer[1024];
    int linea_actual = 0;
    
    rewind(contexto->query_file); //Vuelve al principio el puntero, no se si hay otra funcion en commons asi
    
    while (linea_actual < contexto->program_counter && fgets(buffer, sizeof(buffer), contexto->query_file)) {//Esto es como un pc en una cpu
        linea_actual++;
    }
    
    if (fgets(buffer, sizeof(buffer), contexto->query_file)) {
        buffer[strcspn(buffer, "\n")] = 0;  //Anula el salto de linea
        
        log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", contexto->query_id, contexto->program_counter, buffer);
        
        t_instruction* instruction = parsear_instruccion(buffer);
        if (instruction) {
            ejecutar_instruccion(contexto, instruction);
            liberar_instruccion(instruction);
        } else {
            log_error(logger, "Query %d: Error parseando instrucción en PC %d: %s", contexto->query_id, contexto->program_counter, buffer);
        }
        
        contexto->program_counter++;
    } else {//Recorrio todo y si no hay mas lineas
        log_info(logger, "Query %d: No hay más instrucciones, terminando query", contexto->query_id); 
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
    
    // No tengo idea de como hacer esto de otra forma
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
            inst->tamaño = atoi(tokens[2]);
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
            inst->tamaño = atoi(tokens[3]);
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
    
    // Liberar memoria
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
    

    log_info(logger, "Query %d: CREATE %s:%s", contexto->query_id, 
             inst->file_name ? inst->file_name : "NULL", 
             inst->tag_name ? inst->tag_name : "NULL");
    
}

void ejecutar_truncate(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", contexto->query_id);
    
    log_info(logger, "Query %d: TRUNCATE %s:%s %d", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL",
             inst->tamaño);
    

}

void ejecutar_write(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: WRITE", contexto->query_id);
    
    log_info(logger, "Query %d: WRITE %s:%s %d %s", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL",
             inst->direccion_base,
             inst->contenido ? inst->contenido : "NULL");
    

}

void ejecutar_read(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: READ", contexto->query_id);
    
    log_info(logger, "Query %d: READ %s:%s %d %d", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL",
             inst->direccion_base,
             inst->tamaño);
    
    //Simulacionp para check 2
    char contenido_simulado[256];
    snprintf(contenido_simulado, sizeof(contenido_simulado), "CONTENIDO_SIMULADO_Q%d", contexto->query_id);
    
    enviar_lectura_a_master(contexto->query_id, inst->file_name, inst->tag_name, contenido_simulado);
    
}

void ejecutar_tag(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: TAG", contexto->query_id);
    
    log_info(logger, "Query %d: TAG %s:%s %s:%s", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL",
             inst->file_destino ? inst->file_destino : "NULL",
             inst->tag_destino ? inst->tag_destino : "NULL");
    

}

void ejecutar_commit(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: COMMIT", contexto->query_id);
    
    log_info(logger, "Query %d: COMMIT %s:%s", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL");
    

}

void ejecutar_flush(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", contexto->query_id);
    
    log_info(logger, "Query %d: FLUSH %s:%s", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL");
    

}

void ejecutar_delete(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: DELETE", contexto->query_id);
    
    log_info(logger, "Query %d: DELETE %s:%s", contexto->query_id,
             inst->file_name ? inst->file_name : "NULL",
             inst->tag_name ? inst->tag_name : "NULL");
    
}

void ejecutar_end(t_query_context* contexto, t_instruction* inst) {
    log_info(logger, "## Query %d: - Instrucción realizada: END", contexto->query_id);
    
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
    
    ejecutar_query(params->query_id, params->path_query);
    
    notificar_fin_query(params->query_id);
    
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
                      sizeof(uint32_t) + strlen(file_name ? file_name : "") + 1 + // file_name
                      sizeof(uint32_t) + strlen(tag_name ? tag_name : "") + 1 +   // tag_name  
                      sizeof(uint32_t) + strlen(contenido) + 1;                   // contenido
    
    t_buffer* buffer = buffer_create(buffer_size);
    
    // Agregar datos al buffer
    buffer_add_int(buffer, query_id);
    buffer_add_string(buffer, strlen(file_name ? file_name : "") + 1, file_name ? file_name : "");
    buffer_add_string(buffer, strlen(tag_name ? tag_name : "") + 1, tag_name ? tag_name : "");
    buffer_add_string(buffer, strlen(contenido) + 1, contenido);
    
    // Crear paquete y enviar usando un opcode específico para lecturas
    t_paquete* paquete = crear_paquete(HANDSHAKE, buffer); 
    
    if (enviar_paquete(fd_master, paquete) <= 0) {
        log_error(logger, "Error enviando lectura de Query %d al Master", query_id);
    }
    
    eliminar_paquete(paquete);
}