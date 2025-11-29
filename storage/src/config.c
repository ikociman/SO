#include "config.h"

t_cnf* config = NULL;
t_log* logger = NULL;
t_superblock* superblock = NULL;
t_bitarray* bitmap = NULL;
void* memoria_mapeada = NULL;
size_t tamanio_bitmap = 0;

void inicializar_configs(char* path_config){
    t_config* cnf = config_create(path_config);
    
    if(cnf == NULL){
        fprintf(stderr, "No se pudo cargar el archivo de configuración: %s\n", path_config);
        fprintf(stderr, "Asegurate de que el archivo exista y tenga el formato correcto.\n");
        exit(EXIT_FAILURE);
    }

    config = malloc(sizeof(t_cnf));

    config->puerto = config_get_int_value(cnf, "PUERTO_ESCUCHA");

    if(strcmp("TRUE", config_get_string_value(cnf, "FRESH_START"))==0){
        config->fresh_start=true;
    } else {
        config->fresh_start=false;
    }

    config->punto_montaje = strdup(config_get_string_value(cnf,"PUNTO_MONTAJE"));
    config->log_level = log_level_from_string(config_get_string_value(cnf, "LOG_LEVEL"));
    config->retardo_operacion = config_get_int_value(cnf, "RETARDO_OPERACION");
    config->retardo_acceso_bloque = config_get_int_value(cnf, "RETARDO_ACCESO_BLOQUE");

    config_destroy(cnf);
    
    logger = log_create("storage.log", "STORAGE", true, config->log_level);
    log_debug(logger, "Config y logger creados, punto de montaje: %s, puerto: %d", 
              config->punto_montaje, config->puerto);
}

///////////////
// FILESYTEM //
///////////////

// Todas las funciones que comienzan con "path", son usadas en la construccion
// del nombre del archivo (desde el directorio raiz) y de manera dinamica, sin
// usar tamaños fijos.

char* path_superblock(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/superblock.config", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/superblock.config", punto_montaje);
    return result;
}

char* path_bitmap(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/bitmap.bin", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/bitmap.bin", punto_montaje);
    return result;
}

char* path_blocks_hash_index(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/blocks_hash_index.config", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/blocks_hash_index.config", punto_montaje);
    return result;
}

char* path_physical_blocks_dir(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/physical_blocks", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/physical_blocks", punto_montaje);
    return result;
}

char* path_files_dir(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files", punto_montaje);
    return result;
}

char* path_physical_block(char* punto_montaje, int block_num) {
    int tamanio = snprintf(NULL, 0, "%s/block%04d.dat", punto_montaje, block_num);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/block%04d.dat", punto_montaje, block_num);
    return result;
}

char* path_initial_file_dir(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files/initial_file", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/initial_file", punto_montaje);
    return result;
}

char* path_initial_file_base_dir(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files/initial_file/BASE", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/initial_file/BASE", punto_montaje);
    return result;
}

char* path_initial_file_metadata(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files/initial_file/BASE/metadata.config", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/initial_file/BASE/metadata.config", punto_montaje);
    return result;
}

char* path_initial_file_logical_blocks_dir(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files/initial_file/BASE/logical_blocks", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/initial_file/BASE/logical_blocks", punto_montaje);
    return result;
}

char* path_initial_file_logical_block_0(char* punto_montaje) {
    int tamanio = snprintf(NULL, 0, "%s/files/initial_file/BASE/logical_blocks/000000.dat", punto_montaje);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/initial_file/BASE/logical_blocks/000000.dat", punto_montaje);
    return result;
}

void inicializar_superblock() {
    char* path = path_superblock(config->punto_montaje);
    
    t_config* superblock_config = config_create(path);
    if (superblock_config == NULL) {
        detener_ejecucion("No se pudo cargar el archivo de configuración superblock.config.");
    }
    
    superblock = malloc(sizeof(t_superblock));
    superblock->fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    superblock->block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    tamanio_bloque = superblock->block_size;
    
    config_destroy(superblock_config);
    free(path);

    log_debug(logger, "Superblock inicializado: FS_SIZE=%d, BLOCK_SIZE=%d", 
              superblock->fs_size, superblock->block_size);
}

void inicializar_bitmap() {
    char* path = path_bitmap(config->punto_montaje);
    
    FILE* archivo = fopen(path, "w+b");
    if (archivo == NULL) {
        detener_ejecucion("No se pudo crear el archivo bitmap.bin");
    }
    
    int fd = fileno(archivo);
    int total_bloques = superblock->fs_size / superblock->block_size;
    tamanio_bitmap = (total_bloques + 7) / 8;
    
    if (ftruncate(fd, tamanio_bitmap) != 0) {
        fclose(archivo);
        detener_ejecucion("No se pudo dimensionar el archivo bitmap.bin");
    }
    
    memoria_mapeada = mmap(NULL, tamanio_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (memoria_mapeada == MAP_FAILED) {
        fclose(archivo);
        detener_ejecucion("No se pudo mapear el archivo bitmap.bin");
    }
    
    bitmap = bitarray_create_with_mode((char*)memoria_mapeada, tamanio_bitmap, MSB_FIRST);
    
    // Inicializar todos los bits en 0 (libre)
    for (int i = 0; i < total_bloques; i++) {
        bitarray_clean_bit(bitmap, i);
    }
    
    // Marcar el bloque 0 como ocupado (para initial_file)
    bitarray_set_bit(bitmap, 0);

    // Sincronizar el bitmap mapeado
    if (msync(memoria_mapeada, tamanio_bitmap, MS_SYNC) != 0) {
        log_warning(logger, "No se pudo sincronizar el bitmap");
    }

    fclose(archivo);
    free(path);
    
    log_info(logger, "Bitmap inicializado con %d bloques", total_bloques);
}

void inicializar_blocks_hash_index() {
    char* path = path_blocks_hash_index(config->punto_montaje);
    
    FILE* archivo = fopen(path, "w");
    if (archivo == NULL) {
        free(path);
        detener_ejecucion("No se pudo crear el archivo blocks_hash_index.config");
    }
    
    // Crear contenido inicial con hash del bloque 0
    char* contenido_bloque_0 = malloc(superblock->block_size);
    memset(contenido_bloque_0, '0', superblock->block_size);
    
    char* hash = crypto_md5(contenido_bloque_0, superblock->block_size);
    fprintf(archivo, "%s=block0000\n", hash);
    
    fclose(archivo);

    free(contenido_bloque_0);
    free(hash);
    free(path);
    
    log_info(logger, "Archivo blocks_hash_index.config creado");
}

void inicializar_physical_blocks() {
    char* path = path_physical_blocks_dir(config->punto_montaje);
    
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        free(path);
        detener_ejecucion("No se pudo crear el directorio physical_blocks");
    }
    
    int total_bloques = superblock->fs_size / superblock->block_size;
    
    for (int i = 0; i < total_bloques; i++) {
        char* block_path = path_physical_block(path, i);
        
        FILE* archivo = fopen(block_path, "w");
        if (archivo == NULL) {
            free(block_path);
            free(path);
            detener_ejecucion("No se pudo crear un bloque físico");
        }
        
        int fd = fileno(archivo);
        
        if (i == 0) {
            // Bloque 0: llenar con '0'
            char* zeros = malloc(superblock->block_size);
            memset(zeros, '0', superblock->block_size);
            fwrite(zeros, 1, superblock->block_size, archivo);
            free(zeros);
        } else {
            // Otros bloques: tamaño correcto usando ftruncate
            if (ftruncate(fd, superblock->block_size) != 0) {
                fclose(archivo);
                free(block_path);
                free(path);
                detener_ejecucion("No se pudo dimensionar el bloque físico");
            }
        }
        
        fclose(archivo);
        free(block_path);
    }
    
    free(path);
    log_info(logger, "Directorio physical_blocks creado con %d bloques", total_bloques);
}

void inicializar_files() {
    char* path = path_files_dir(config->punto_montaje);
    
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        free(path);
        detener_ejecucion("No se pudo crear el directorio Files");
    }

    free(path);
    
    log_info(logger, "Directorio files creado");
}

int existe_archivo(const char* path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return -1;
    }
    return 0;
}


void crear_initial_file() {
    char* base_path = path_initial_file_dir(config->punto_montaje);
    char* tag_path = path_initial_file_base_dir(config->punto_montaje);
    char* metadata_path = path_initial_file_metadata(config->punto_montaje);
    char* logical_blocks_path = path_initial_file_logical_blocks_dir(config->punto_montaje);
    char* logical_block_path = path_initial_file_logical_block_0(config->punto_montaje);
    char* dir_physical = path_physical_blocks_dir(config->punto_montaje);
    char* physical_block_path = path_physical_block(dir_physical, 0);
    
    // Crear directorios
    if (mkdir(base_path, 0755) != 0 && errno != EEXIST) {
        free(base_path);
        free(tag_path);
        free(metadata_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(dir_physical);
        free(physical_block_path);
        detener_ejecucion("No se pudo crear el file initial_file");
    }
    
    if (mkdir(tag_path, 0755) != 0 && errno != EEXIST) {
        free(base_path);
        free(tag_path);
        free(metadata_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(dir_physical);
        free(physical_block_path);
        detener_ejecucion("No se pudo crear el tag BASE");
    }
    
    if (mkdir(logical_blocks_path, 0755) != 0 && errno != EEXIST) {
        free(base_path);
        free(tag_path);
        free(metadata_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(dir_physical);
        free(physical_block_path);
        detener_ejecucion("No se pudo crear el directorio logical_blocks");
    }
    
    // Crear metadata
    FILE* metadata_file = fopen(metadata_path, "w");
    if (metadata_file == NULL) {
        free(base_path);
        free(tag_path);
        free(metadata_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(dir_physical);
        free(physical_block_path);
        detener_ejecucion("No se pudo crear el archivo metadata");
    }
    
    fprintf(metadata_file, "TAMANIO=%d\n", superblock->block_size);
    fprintf(metadata_file, "BLOCKS=[0]\n");
    fprintf(metadata_file, "ESTADO=COMMITED\n");
    fclose(metadata_file);
    
    // Crear hard link
    if (link(physical_block_path, logical_block_path) == -1) {
        perror("link");
        log_error(logger, "Error creando hard link: %s -> %s", physical_block_path, logical_block_path);
        free(base_path);
        free(tag_path);
        free(metadata_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(dir_physical);
        free(physical_block_path);
        detener_ejecucion("No se pudo crear el hard link del initial_file");
    }
    
    // Cleanup
    free(base_path);
    free(tag_path);
    free(metadata_path);
    free(logical_blocks_path);
    free(logical_block_path);
    free(dir_physical);
    free(physical_block_path);
    
    log_info(logger, "Initial_file creado con tag BASE");
}

void crear_estructura_inicial_raiz() {
    if (mkdir(config->punto_montaje, 0755) != 0) {
        if (errno != EEXIST) {
            detener_ejecucion("No se pudo crear el directorio inicial.");
        } else {
            log_warning(logger, "Directorio de punto de montaje ya existía: %s", config->punto_montaje);
        }
    }

    t_config* superblock_config = config_create("./superblock.config");
    config->fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    config->block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    char* superblock_path = path_superblock(config->punto_montaje);
    
    FILE* file = fopen(superblock_path, "w");
    if (file == NULL) {
        free(superblock_path);
        detener_ejecucion("No se pudo crear el archivo superblock.config.");
    }
    
    fprintf(file, "FS_SIZE=%d\n", config->fs_size);
    fprintf(file, "BLOCK_SIZE=%d\n", config->block_size);
    fclose(file);
    free(superblock_path);
    
    log_info(logger, "Estructura de directorio inicial creada en %s", config->punto_montaje);
}

void eliminar_estructuras_menos_superblock() {
    char* comando = NULL;

    t_config* superblock_config = config_create("./superblock.config");
    config->fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    config->block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    char* superblock_path = path_superblock(config->punto_montaje);
    
    FILE* file = fopen(superblock_path, "w");
    if (file == NULL) {
        free(superblock_path);
        detener_ejecucion("No se pudo crear el archivo superblock.config.");
    }
    
    fprintf(file, "FS_SIZE=%d\n", config->fs_size);
    fprintf(file, "BLOCK_SIZE=%d\n", config->block_size);
    fclose(file);
    free(superblock_path);
    
    asprintf(&comando, 
             "find '%s' -mindepth 1 -maxdepth 1 ! -name 'superblock.config' -exec rm -rf {} +", 
             config->punto_montaje);
    
    if (comando != NULL) {
        log_debug(logger, "Limpiando directorio: %s", config->punto_montaje);
        int result = system(comando);
        if (result != 0) {
            log_warning(logger, "Advertencia al limpiar el directorio (código: %d)", result);
        }
        free(comando);
    }
}

void inicializar_filesystem() {
    if (config->fresh_start) {
        log_info(logger, "Modo FRESH_START activado - Formateando filesystem");

        // Si el punto de montaje existe, limpiar todo excepto superblock
        if (existe_archivo(config->punto_montaje) == 0) {
            // Punto de montaje existe. Verificamos si tiene superblock.config.
            char* sb_path = path_superblock(config->punto_montaje);
            if (existe_archivo(sb_path) == 0) {
                log_debug(logger, "Punto de montaje existente y con superblock - Limpiando estructuras");
                eliminar_estructuras_menos_superblock();
            } else {
                // El directorio existe pero no contiene superblock; lo recreamos desde cero
                log_warning(logger, "Punto de montaje existe pero falta superblock.config; recreando estructura inicial");
                // Borrar lo que haya y crear estructura inicial
                char* comando = NULL;
                asprintf(&comando, "rm -rf '%s' && mkdir -p '%s'", config->punto_montaje, config->punto_montaje);
                if (comando) { system(comando); free(comando); }
                crear_estructura_inicial_raiz();
            }
            free(sb_path);
        } else {
            // Si no existe, crear la estructura raíz con superblock
            log_debug(logger, "Creando punto de montaje desde cero");
            crear_estructura_inicial_raiz();
        }
        
        // Inicializar todas las estructuras desde cero
        inicializar_superblock();
        inicializar_bitmap();
        inicializar_blocks_hash_index();
        inicializar_physical_blocks();
        inicializar_files();
        crear_initial_file();
        
        log_info(logger, "Filesystem formateado e inicializado correctamente");
        
    } else {
        log_info(logger, "Modo FRESH_START desactivado - Cargando filesystem existente");
        
        // Verificar que el filesystem existe
        if (existe_archivo(config->punto_montaje) != 0) {
            log_error(logger, "El punto de montaje no existe: %s", config->punto_montaje);
            detener_ejecucion("No se puede cargar un filesystem inexistente con FRESH_START=FALSE");
        }
        
        // Cargar estructuras existentes
        inicializar_superblock();

        // Cargar el bitmap existente
        char* path_bitmap_file = path_bitmap(config->punto_montaje);

        FILE* archivo = fopen(path_bitmap_file, "r+b");
        if (archivo == NULL) {
            free(path_bitmap_file);
            detener_ejecucion("No se pudo abrir el archivo bitmap.bin existente");
        }

        int fd = fileno(archivo);
        int total_bloques = superblock->fs_size / superblock->block_size;
        tamanio_bitmap = (total_bloques + 7) / 8;

        // Verificar tamaño del archivo
        struct stat st;
        if (fstat(fd, &st) != 0) {
            fclose(archivo);
            free(path_bitmap_file);
            detener_ejecucion("No se pudo stat del archivo bitmap.bin");
        }

        if ((size_t)st.st_size < tamanio_bitmap) {
            fclose(archivo);
            free(path_bitmap_file);
            detener_ejecucion("El archivo bitmap.bin es más pequeño de lo esperado");
        }

        memoria_mapeada = mmap(NULL, tamanio_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (memoria_mapeada == MAP_FAILED) {
            fclose(archivo);
            free(path_bitmap_file);
            detener_ejecucion("No se pudo mapear el archivo bitmap.bin existente");
        }

        bitmap = bitarray_create_with_mode((char*)memoria_mapeada, tamanio_bitmap, MSB_FIRST);

        fclose(archivo);
        free(path_bitmap_file);

        log_info(logger, "Bitmap cargado desde disco con %d bloques", total_bloques);
        log_info(logger, "Filesystem cargado correctamente desde: %s", config->punto_montaje);
    }
}

void free_configs() {
    if (config) {
        if (config->punto_montaje) free(config->punto_montaje);
        free(config);
        config = NULL;
    }
    
    if (superblock) {
        free(superblock);
        superblock = NULL;
    }

    if (memoria_mapeada && memoria_mapeada != MAP_FAILED && tamanio_bitmap > 0) {
        if (msync(memoria_mapeada, tamanio_bitmap, MS_SYNC) != 0) {
            log_warning(logger, "msync del bitmap falló: %s", strerror(errno));
        }
    }

    if (bitmap) {
        bitarray_destroy(bitmap);
        bitmap = NULL;
    }

    if (memoria_mapeada && memoria_mapeada != MAP_FAILED && tamanio_bitmap > 0) {
        if (munmap(memoria_mapeada, tamanio_bitmap) != 0) {
            log_warning(logger, "munmap del bitmap falló: %s", strerror(errno));
        }
        memoria_mapeada = NULL;
        tamanio_bitmap = 0;
    }
    
    if (logger) {
        log_destroy(logger);
        logger = NULL;
    }
}