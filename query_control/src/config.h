#ifndef CONFIG_H
#define CONFIG_H

#include "includes.h"

// Estructura de configuracion
typedef struct {
    int puerto;
    char* ip;
    t_log_level log_level;
} t_cnf;

// Variables globales
extern t_cnf* config;
extern t_log* logger;

// Funciones públicas
void inicializar_configs(int argc, char *argv[]);
void free_configs();

#endif // CONFIG_H
