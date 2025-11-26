#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

typedef enum {
    ESTADO_READY=0,
    ESTADO_EXEC=1,
    ESTADO_EXIT=2
} t_estados;

typedef struct {
    int query_id;              // Identificador único autoincremental
    int prioridad;             // Prioridad de la query (0 es la más alta)
    int prioridad_original;    // Para tracking de aging
    int program_counter;       // PC: línea actual de ejecución
    char* path_query;               // Path del archivo de query
    t_estados estado;          // Estado actual: READY, EXEC, EXIT    
    // Para conexión con Query Control
    int socket_query_control;       // Socket del QC asociado    
    // Para Worker asignado
    int worker_fd;                  // FD del worker    
    // Para aging
    int tiempo_ingreso_ready;   // Timestamp en ms cuando ingresó a READY
    int tiempo_ultima_actualizacion_aging; // Última vez que se aplicó aging    
    // Información adicional útil
    int tiempo_creacion;        // Para estadísticas
    bool fue_desalojada;            // Si fue desalojada alguna vez 
    bool query_control_desconectada;
} t_pcb;

typedef struct {
    char* id;
    int pid_asociado;  
    sem_t asignado; 
    int fd;  
} t_worker;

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
