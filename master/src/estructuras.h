#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

typedef enum {
    ESTADO_READY=0,
    ESTADO_EXEC=1,
    ESTADO_EXIT=2
} t_estados;

typedef struct t_worker t_worker;

typedef struct {
    int query_id;
    int prioridad;
    int prioridad_original;
    int program_counter;
    char* path_query;
    t_estados estado;
    int socket_query_control;
    int worker_fd;
    int tiempo_ingreso_ready;
    int tiempo_ultima_actualizacion_aging;
    int64_t timestamp_ingreso_ready;
    bool fue_desalojada;
    bool query_control_desconectada;
    bool solicitud_desalojo;
    t_worker* worker;  // Ahora funciona
} t_pcb;

struct t_worker {
    char* id;
    int pid_asociado;
    sem_t asignado;
    int fd;
    t_pcb* pcb;
};

typedef struct {
    int pid;
    char* path;    
    int pc;
} dispatch;

typedef struct {
    int query_id;
    char* file_name;    
    char* tag_name;    
    char* contenido;
} t_read;

#endif
