#include "config.h"

t_cnf* config;
t_log* logger;

void inicializar_configs(){
    t_config* cnf = config_create("storage.config");
    
    if(cnf == NULL){
        detener_ejecucion("No se pudo cargar el archivo de configuración master.config. Asegurate estar ejecutando dentro de la carpeta master con ./bin/master ...");        
    }

    config = malloc(sizeof(t_cnf));

    config->puerto = config_get_int_value(cnf, "PUERTO_ESCUCHA");

    if(strcmp("TRUE", config_get_string_value(cnf, "FRESH_START"))==0){
        config->fresh_start=true;
    } else {
        config->fresh_start=false;
    }

    config->punto_montaje = strdup(config_get_string_value(cnf,"PUNTO_MONTAJE"));
    config->log_level = log_level_from_string(config_get_string_value(cnf, "LOG_LEVEL"));
    config->retardo_operacion = config_get_int_value(cnf, "RETARDO_OPERACION");
    config->retardo_acceso_bloque = config_get_int_value(cnf, "RETARDO_ACCESO_BLOQUE");

    config_destroy(cnf);
    logger = log_create("storage.log", "STORAGE", true, config->log_level);
    log_debug(logger, "config y logger creados, punto de montaje: %s, puerto: %d", config->punto_montaje, config->puerto);
}   

void free_configs(){
    free(config->punto_montaje);
    free(config);
    log_destroy(logger);
}