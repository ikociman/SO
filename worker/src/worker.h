#ifndef WORKER_H
#define WORKER_H
#include <includes.h>


// Estructura de configuración
typedef struct {
    char* ip_master;
    int puerto_master;
    char* ip_storage;
    int puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_queries;
    char* log_level;
} t_worker_config;

// Variables globales
t_log* logger = NULL;
t_worker_config* config = NULL;
char* worker_id = NULL;
int fd_master = -1;
int fd_storage = -1;
int tam_bloque = 0;
bool worker_activo = true;
t_paquete* crear_paquete_vacio();

extern int fd_storage;
extern int tam_bloque;
extern bool worker_activo;

// configs.c
t_worker_config* cargar_configuracion(char* path_config);
void destruir_configuracion(t_worker_config* config);

// worker_storage.c
bool conectar_a_storage(void);
void desconectar_de_storage(void);

// worker_master.c
bool conectar_a_master(void);
void atender_master(void);
void desconectar_de_master(void);
void actualizar_pc_query(int nuevo_pc);
void marcar_query_finalizada(void);
#endif