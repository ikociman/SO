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
    int fs_size;
    int block_size;
} t_cnf;

typedef struct {
    int fs_size;
    int block_size;
} t_superblock;

extern t_cnf* config;
extern t_log* logger;
extern t_superblock* superblock;
extern t_bitarray* bitmap;
extern void* memoria_mapeada;
extern size_t tamanio_bitmap;

void inicializar_configs(char* path_config);

int existe_archivo(const char* path);

void inicializar_filesystem(void);
char* path_superblock(char* punto_montaje);
char* path_bitmap(char* punto_montaje);
char* path_blocks_hash_index(char* punto_montaje);
char* path_physical_blocks_dir(char* punto_montaje);
char* path_files_dir(char* punto_montaje);
char* path_physical_block(char* punto_montaje, int block_num);
char* path_initial_file_dir(char* punto_montaje);
char* path_initial_file_base_dir(char* punto_montaje);
char* path_initial_file_metadata(char* punto_montaje);
char* path_initial_file_logical_blocks_dir(char* punto_montaje);
char* path_initial_file_logical_block_0(char* punto_montaje);
void inicializar_bitmap(void);
void inicializar_blocks_hash_index(void);
void inicializar_physical_blocks(void);
void inicializar_files(void);
void crear_initial_file(void);
void crear_estructura_inicial_raiz(void);
void eliminar_estructuras_menos_superblock(void);

void free_configs();

#endif // CONFIG_H
