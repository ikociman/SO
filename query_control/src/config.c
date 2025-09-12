#include "config.h"

// Definicion de variables Globales
t_cnf* config;
t_log* logger;

void inicializar_configs(int argc, char *argv[]){
    
    if (argc != 4) {
        detener_ejecucion("Uso: ./bin/query_control [archivo_config] [archivo_query] [prioridad]");
    }

    char *ruta_completa = string_from_format("./config/%s", argv[1]); 
    t_config* cnf = config_create(ruta_completa);
    //free(ruta_completa);

    if(cnf == NULL){
        detener_ejecucion("No se pudo cargar el archivo de configuración. Asegurate de que el archivo exista en ./congig/ ...");        
    }
    if(
        config_has_property(cnf, "IP_MASTER") &&
        config_has_property(cnf, "PUERTO_MASTER") &&
        config_has_property(cnf, "LOG_LEVEL")
    ){
        config = malloc(sizeof(t_cnf));
        config->puerto = config_get_int_value(cnf, "PUERTO_MASTER");
        config->ip = strdup(config_get_string_value(cnf, "IP_MASTER"));
        config->log_level = log_level_from_string(config_get_string_value(cnf, "LOG_LEVEL"));
    }else{
        //config_destroy(cnf);
        detener_ejecucion("Falta alguna config base. Asegurate de la config este completa ...");        
    }    
    //config_destroy(cnf);
    logger = log_create("query_control.log", "QUERY CONTROL", true, config->log_level);
    if(logger == NULL){
        detener_ejecucion("Fallo la creacion de query_control.log. Asegurate estar ejecutando dentro de la carpeta query_control con ./bin/query_control ...");
    }
    log_info(logger, "=== Query Control Iniciado ===");
    log_info(logger, "Archivo config: %s", argv[1]);
    log_info(logger, "Archivo query: %s", argv[2]);
    log_info(logger, "Prioridad: %s", argv[3]);
}

// Se libera tanto configs como log
void free_configs(){
    free(config->ip);
    free(config);
    log_destroy(logger);
}