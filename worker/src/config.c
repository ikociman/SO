#include "config.h"

t_cnf* config;
t_log* logger;

void load_configs(char* configs){
    t_config* cnf = config_create(configs);
    
    if(cnf == NULL){
        detener_ejecucion("No se pudo cargar el archivo de configuración del worker Asegurate estar ejecutando dentro de la carpeta worker con ./bin/worker ...");        
    }

    config = malloc(sizeof(t_cnf));
    config-> ip_master = strdup(config_get_string_value(cnf,"IP_MASTER"));
    config-> ip_storage = strdup(config_get_string_value(cnf,"IP_STORAGE"));
    config->puerto_master = config_get_int_value(cnf, "PUERTO_MASTER");
    config->puerto_storage = config_get_int_value(cnf, "PUERTO_STORAGE");
    config->tam_memoria = config_get_int_value(cnf, "TAM_MEMORIA");
    config->retardo_memoria = config_get_int_value(cnf, "RETARDO_MEMORIA");
    config->algoritmo_de_reemplazo = strdup(config_get_string_value(cnf,"ALGORITMO_REEMPLAZO"));
    config->path_queries = strdup(config_get_string_value(cnf,"PATH_QUERIES"));
    config->log_level = log_level_from_string(config_get_string_value(cnf, "LOG_LEVEL"));

    config_destroy(cnf);
    logger = log_create("worker.log", "WORKER", true, config->log_level);
    log_debug(logger, "config y logger creados, algoritmo de reemplazo: %s, puerto_master: %d, puerto_storage: %d", config->algoritmo_de_reemplazo, config->puerto_master,config->puerto_storage);
}   

void free_configs(){
    free(config);
    log_destroy(logger);
}