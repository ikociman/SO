#ifndef QUERY_INTERPRETER_H
#define QUERY_INTERPRETER_H

#include "includes.h"

// Tipos de instrucciones
typedef enum {
    INST_CREATE,
    INST_TRUNCATE,
    INST_WRITE,
    INST_READ,
    INST_TAG,
    INST_COMMIT,
    INST_FLUSH,
    INST_DELETE,
    INST_END,
    INST_UNKNOWN
} t_instruction_type;

// Estructura para representar una instrucción
typedef struct {
    t_instruction_type type;
    char* file_name;
    char* tag_name;
    int direccion_base;
    int tamanio;
    int tamanio_contenido;
    char* contenido;
    char* file_destino;
    char* tag_destino;
} t_instruction;


typedef struct {
    int query_id;
    char* path_query;
    FILE* query_file;
    int program_counter;
    bool query_terminada;
} t_query_context;


typedef struct {
    int query_id;
    char* path_query;
    int program_counter;
} t_query_params;

typedef enum {
    FINALIZACION_SUCCESS = 0,
    ERROR_FILE_INEXISTENTE = 1,
    ERROR_TAG_INEXISTENTE = 2,
    ERROR_FILE_PREEXISTENTE = 3,
    ERROR_TAG_PREEXISTENTE = 4,
    ERROR_ESPACIO_INSUFICIENTE = 5,
    ERROR_ESCRITURA_NO_PERMITIDA = 6,
    ERROR_FUERA_DE_LIMITE = 7,
    ERROR_DESCONEXION_WORKER = 8,
    ERROR_ARCHIVO_QUERY = 9,
    ERROR_PARSE_QUERY = 10,
    ERROR_DESCONOCIDO = 11
} t_motivo_finalizacion;

void ejecutar_query(int query_id, char* path_query,int pc_inicial);
void procesar_instruccion(t_query_context* context);
t_instruction* parsear_instruccion(char* linea);
void ejecutar_instruccion(t_query_context* context, t_instruction* instruction);
void liberar_instruccion(t_instruction* instruction);

// Funciones para cada tipo de instrucción
void ejecutar_create(t_query_context* context, t_instruction* inst);
void ejecutar_truncate(t_query_context* context, t_instruction* inst);
void ejecutar_write(t_query_context* context, t_instruction* inst);
void ejecutar_read(t_query_context* context, t_instruction* inst);
void ejecutar_tag(t_query_context* context, t_instruction* inst);
void ejecutar_commit(t_query_context* context, t_instruction* inst);
void ejecutar_flush(t_query_context* context, t_instruction* inst);
void ejecutar_delete(t_query_context* context, t_instruction* inst);
void ejecutar_end(t_query_context* context, t_instruction* inst);
void procesar_instruccion(t_query_context* contexto);
//EXT
void notificar_error_a_master(int query_id, t_motivo_finalizacion motivo);

// Utilidades del query interpreter
char* obtener_path_completo(char* nombre_query);
void parsear_file_tag(char* file_tag, char** file_name, char** tag_name);

// Funciones para manejo de hilos de queries
void* ejecutar_query_hilo(void* args);
void notificar_fin_query(int query_id);
void enviar_lectura_a_master(int query_id, char* file_name, char* tag_name, char* contenido);

t_buffer* crear_contexto_error(t_motivo_finalizacion motivo);
void enviar_error(int fd, t_motivo_finalizacion motivo);

#endif // QUERY_INTERPRETER_H