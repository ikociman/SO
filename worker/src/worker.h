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


typedef struct {
    bool en_ejecucion;
    int query_id;
    int pc_actual;
    pthread_t hilo;
    pthread_mutex_t mutex;
    bool parar;
} t_query_activa;
extern t_query_activa query_actual;

// Variables globales
extern t_log* logger;
extern t_worker_config* config;
extern char* worker_id;
extern int fd_master;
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