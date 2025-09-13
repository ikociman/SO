#include <includes.h>
#include <worker.h>
t_worker_config* cargar_configuracion(char* path_config) {
    t_config* config_file = config_create(path_config);
    if (!config_file) {
        return NULL;
    }
    
    t_worker_config* config = malloc(sizeof(t_worker_config));
    config->ip_master = string_duplicate(config_get_string_value(config_file, "IP_MASTER"));
    config->puerto_master = config_get_int_value(config_file, "PUERTO_MASTER");
    config->ip_storage = string_duplicate(config_get_string_value(config_file, "IP_STORAGE"));
    config->puerto_storage = config_get_int_value(config_file, "PUERTO_STORAGE");
    config->tam_memoria = config_get_int_value(config_file, "TAM_MEMORIA");
    config->retardo_memoria = config_get_int_value(config_file, "RETARDO_MEMORIA");
    config->algoritmo_reemplazo = string_duplicate(config_get_string_value(config_file, "ALGORITMO_REEMPLAZO"));
    config->path_queries = string_duplicate(config_get_string_value(config_file, "PATH_SCRIPTS"));
    config->log_level = string_duplicate(config_get_string_value(config_file, "LOG_LEVEL"));
    
    config_destroy(config_file);
    return config;
}

void destruir_configuracion(t_worker_config* config) {
    if (config) {
        free(config->ip_master);
        free(config->ip_storage);
        free(config->algoritmo_reemplazo);
        free(config->path_queries);
        free(config->log_level);
        free(config);
    }
}