#ifndef CONFIG_H
#define CONFIG_H

#include "includes.h"

typedef struct {
    int puerto;
    bool fresh_start;
    char* punto_montaje;
    int retardo_operacion;
    int retardo_acceso_bloque;
    t_log_level log_level;
} t_cnf;

extern t_cnf* config;
extern t_log* logger;

void inicializar_configs(void);

void free_configs();

#endif // CONFIG_H
