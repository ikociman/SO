#ifndef CONFIG_H
#define CONFIG_H

#include "includes.h"

// Estructura de configuracion
typedef struct {
    int puerto;
    char* planificador;
    int tiempo_aging;
    t_log_level log_level;
    char* log_file;
    bool log_console;
    bool show_errors;
} t_cnf;

// Variables globales
extern t_cnf* config;
extern t_log* logger;

// Funciones públicas
void inicializar_configs(char* config_file);

void free_configs();

#endif // CONFIG_H
