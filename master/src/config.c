#include "config.h"

// Definicion de variables Globales
t_cnf* config;
t_log* logger;

void inicializar_configs(char* config_file){
    // Variable global del Master
    t_config* cnf = config_create("master.config");    
    if(cnf == NULL){
        detener_ejecucion("No se pudo cargar el archivo de configuración master.config. Asegurate estar ejecutando dentro de la carpeta master con ./bin/master ...");        
    }
    if(
        config_has_property(cnf, "PUERTO_ESCUCHA") &&
        config_has_property(cnf, "ALGORITMO_PLANIFICACION") &&
        config_has_property(cnf, "TIEMPO_AGING") &&
        config_has_property(cnf, "LOG_LEVEL")
    ){
        config = malloc(sizeof(t_cnf));
        config->puerto = config_get_int_value(cnf, "PUERTO_ESCUCHA");
        // Es importante reservar memoria limpia con strdup, 
        // asi me encargo de que cuando haga el destroy de la 
        // config no me cargo los datos del tipo char* que necesitan 
        // mem dinamica que no se reserva en el malloc de la estructura
        config->planificador = strdup(config_get_string_value(cnf, "ALGORITMO_PLANIFICACION"));
        config->tiempo_aging = config_get_int_value(cnf, "TIEMPO_AGING");
        config->log_level = log_level_from_string(config_get_string_value(cnf, "LOG_LEVEL"));
        // Parametros Adiciocionales
        // Setear log file desde la config
        if(config_has_property(cnf, "LOG_FILE")){
            config->log_file = strdup(config_get_string_value(cnf, "LOG_FILE"));
        }else{
            config->log_file = "master.log";
        }
        // Setear si se muestra por consola
        if(config_has_property(cnf, "LOG_CONSOLE")){
            if(config_get_int_value(cnf, "LOG_CONSOLE")==1){
                config->log_console = true;
            }else{
                config->log_console = false;
            }            
        }else{
            config->log_console = true;
        }

        // Setear si se muestran errores por consola
        if(config_has_property(cnf, "SHOW_ERRORS")){
            if(config_get_int_value(cnf, "SHOW_ERRORS")==1){
                config->show_errors = true;
            }else{
                config->show_errors = false;
            }            
        }else{
            config->show_errors = false;
        }
    }else{
        config_destroy(cnf);
        detener_ejecucion("Falta alguna config base en master.config. Asegurate estar ejecutando dentro de la carpeta master con ./bin/master ...");        
    }    
    config_destroy(cnf);
    logger = log_create(config->log_file, "MASTER", config->log_console, config->log_level);
    if(logger == NULL){
        detener_ejecucion("Fallo la creacion del log. Asegurate estar ejecutando dentro de la carpeta master con ./bin/master ...");
    }
}

// Se libera tanto configs como log
void free_configs(){
    free(config->log_file);
    free(config->planificador);
    free(config);
    log_destroy(logger);
}