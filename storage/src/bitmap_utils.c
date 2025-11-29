#include "bitmap_utils.h"

int link_logical_to_physical(const char* physical_path, const char* logical_path) {
    // Crea logical_blocks/000123.dat como hard link a physical_blocks/block0123.dat
    if (link(physical_path, logical_path) == -1) {
        // Manejar EXDEV (distinto FS), EEXIST, ENOENT, EPERM, etc.
        return -1;
    }
    return 0;
}

int fs_find_first_free(void) {
    size_t max = bitarray_get_max_bit(bitmap); // cantidad de bits totales
    for (size_t i = 0; i < max; i++) {
        if (!bitarray_test_bit(bitmap, i)) return (int)i;
    }
    return -1; // sin espacio
}

int fs_alloc_block(void) {
    int idx = fs_find_first_free();
    if (idx < 0) return -ENOSPC;

    // Asegurá existencia/dimensión del bloque físico
    log_debug(logger, "fs_alloc_block: buscando crear/abrir block físico %d", idx);
    char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
    char* phys = path_physical_block(dir_phys, idx);
    log_debug(logger, "fs_alloc_block: path físico=%s", phys);
    FILE* f = fopen(phys, "r+b");
    if (!f) {
        // si no existe, crearlo
        log_debug(logger, "fs_alloc_block: %s no existe, creando...", phys);
        f = fopen(phys, "w+b");
        if (!f) { log_error(logger, "fs_alloc_block: fopen(w+b) falló para %s (errno=%d)", phys, errno); free(dir_phys); free(phys); return -EIO; }
        int fd = fileno(f);
        log_debug(logger, "fs_alloc_block: ftruncate inicio fd=%d size=%d", fd, superblock->block_size);
        if (ftruncate(fd, superblock->block_size) != 0) { log_error(logger, "fs_alloc_block: ftruncate falló para %s (errno=%d)", phys, errno); fclose(f); free(dir_phys); free(phys); return -EIO; }  // tamaño real de bloque
        log_debug(logger, "fs_alloc_block: ftruncate ok para %s", phys);
    }
    fclose(f);

    // Marcar ocupado + flush
    log_debug(logger, "fs_alloc_block: marcando bit %d en bitmap", idx);
    bitarray_set_bit(bitmap, idx);
    log_debug(logger, "fs_alloc_block: bit marcado, llamando msync(...) para sincronizar bitmap");
    if (msync(memoria_mapeada, tamanio_bitmap, MS_SYNC) != 0) {
        log_warning(logger, "msync() falló al reservar bloque %d (errno=%d)", idx, errno);
    } else {
        log_debug(logger, "fs_alloc_block: msync ok para bitmap");
    }

    log_info(logger, "Bloque Físico Reservado: %d", idx);
    free(dir_phys); free(phys);
    return idx;
}

int fs_free_block(int idx) {
    // Pre: ya quitaste los hard links lógicos con unlink()
    char* dir_phys = path_physical_blocks_dir(config->punto_montaje);
    char* phys = path_physical_block(dir_phys, idx);

    struct stat st;
    if (stat(phys, &st) != 0) { free(dir_phys); free(phys); return -ENOENT; }

    // Solo limpio si nadie referencia el físico
    if (st.st_nlink == 0) {
        bitarray_clean_bit(bitmap, idx);
        if (msync(memoria_mapeada, tamanio_bitmap, MS_SYNC) != 0) {
            log_warning(logger, "msync() falló al liberar bloque %d", idx);
        }
        log_info(logger, "Bloque Físico Liberado: %d", idx);
        // opcional: remove(phys); // si querés liberar inodo/espacio
    } else {
        log_debug(logger, "Bloque %d aún referenciado (st_nlink=%lu), no libero bitmap", idx, (unsigned long)st.st_nlink);
    }

    free(dir_phys); free(phys);
    return 0;
}

int unlink_logical_to_physical(const char* physical_path, const char* logical_path) {
    if (!physical_path || !logical_path) { errno = EINVAL; return -1; }

    struct stat stP, stL;
    if (stat(physical_path, &stP) == -1) return -1;       // físico debe existir
    if (stat(logical_path,  &stL) == -1) return -1;       // lógico debe existir

    // Verificá que logical_path sea un hard link al MISMO inode que physical_path
    if (!(stP.st_dev == stL.st_dev && stP.st_ino == stL.st_ino)) {
        errno = EXDEV;                                     // “no apuntan al mismo inode”
        return -1;
    }

    // Importante: esto elimina SOLO el nombre lógico.
    // El archivo real permanece mientras exista physical_path (st_nlink>=2).
    if (unlink(logical_path) == -1) return -1;            // quita la entrada de directorio

    return 0;
}

    //VERIFICACION DE EXISTENCIA DE FILE:TAG si existe devuelve 0, sino -1
verificacion_t verificar_existencia_file_tag(t_file* file) {
    // Path al file
    int size_file = snprintf(NULL, 0, "%s/files/%s",
        config->punto_montaje,
        file->nombre_file
    );
    char* path_file = malloc(size_file + 1);
    sprintf(path_file, "%s/files/%s",
        config->punto_montaje,
        file->nombre_file
    );

    if (access(path_file, F_OK) != 0) {
        free(path_file);
        return FILE_NO_EXISTE;
    }

    // Path al tag dentro del file
    int size_tag = snprintf(NULL, 0, "%s/%s", path_file, file->tag);
    char* path_tag = malloc(size_tag + 1);
    sprintf(path_tag, "%s/%s", path_file, file->tag);

    free(path_file);

    if (access(path_tag, F_OK) != 0) {
        free(path_tag);
        return TAG_NO_EXISTE;
    }

    free(path_tag);
    return FILE_Y_TAG_EXISTEN;
}

int verificar_limite_tamanio_file(t_file* file, int offset, int tamanio) {

    char* path = obtener_path_file(file);
    t_config* metadata_config = obtener_metadata_congfig(path);

    int tamanio_tag = config_get_int_value(metadata_config, "TAMANIO");
    log_info(logger, "Offset solicitado: %d", offset);
    log_info(logger, "Tamaño solicitado: %d", tamanio);
    log_info(logger, "Tamaño del tag: %d", tamanio_tag);
    config_destroy(metadata_config);
    free(path);

    if(offset + tamanio > tamanio_tag){
        log_error(logger, "Límite de tamaño excedido");
        return -1;
    }

    return 0;
}

int verificar_estado_file_tag(t_file* file){
    char* path = obtener_path_file(file);

    t_config* metadata_config = obtener_metadata_congfig(path);

    char* estado = config_get_string_value(metadata_config, "ESTADO");

    log_debug(logger, "Estado del file:tag %s:%s es %s", file->nombre_file, file->tag, estado);

    if(strcmp(estado, "COMMITED") == 0){
        // log_error(logger, "Estado COMMITED");
        return -1;
    }

    config_destroy(metadata_config);
    free(path);
    
    return 0;
}

//Devuelve el path completo del file:tag
char* obtener_path_file(t_file* file){
    int tamanio = snprintf(NULL, 0, "%s/files/%s/%s", config->punto_montaje, file->nombre_file, file->tag);
    char* result = malloc(tamanio + 1);
    snprintf(result, tamanio + 1, "%s/files/%s/%s", config->punto_montaje, file->nombre_file, file->tag);

    return result;
}

t_config* obtener_metadata_congfig(char* path_file_tag){
    char* metadata_path = malloc(strlen(path_file_tag) + strlen("/metadata.config") + 1);
    sprintf(metadata_path, "%s/metadata.config", path_file_tag);
    t_config* metadata_config = config_create(metadata_path);
    if (metadata_config == NULL) {
        free(metadata_path);
        detener_ejecucion("No se pudo cargar el archivo de configuración metadata.config.");
    }
    free(metadata_path);
    return metadata_config;

}

// Construye el path al bloque lógico (padding 6) a partir del base (offset)
char* obtener_bloque_logico(t_file* file, int base){
    char* path_file_tag = obtener_path_file(file);

    int nro_bloque_logico = base / superblock->block_size;

    /* Construir path: <path_file_tag>/logical_blocks/NNNNNN.dat (6 dígitos con padding) */
    int needed = snprintf(NULL, 0, "%s/logical_blocks/%06d.dat", path_file_tag, nro_bloque_logico);
    char* bloque_logico = malloc(needed + 1);
    if (bloque_logico == NULL) {
        free(path_file_tag);
        return NULL;
    }
    snprintf(bloque_logico, needed + 1, "%s/logical_blocks/%06d.dat", path_file_tag, nro_bloque_logico);

    free(path_file_tag);
    return bloque_logico;
}

// Lee el array BLOCKS desde el metadata.config del file:tag y devuelve el
// bloque físico correspondiente al número de bloque lógico solicitado.
// Retorna -1 en caso de error (archivo no existe, clave faltante, índice fuera de rango, parseo).
int obtener_bloque_fisico(t_file* file, int nro_bloque_logico) {
    if (file == NULL) return -1;

    char* path = obtener_path_file(file);
    t_config* metadata = obtener_metadata_congfig(path);
    if (metadata == NULL) {
        free(path);
        return -1;
    }

    // Usar la función de commons que retorna un array terminado en NULL
    char** blocks_array = config_get_array_value(metadata, "BLOCKS");
    if (blocks_array == NULL) {
        config_destroy(metadata);
        free(path);
        return -1;
    }

    int resultado = -1;
    // Recorrer hasta el índice solicitado
    for (int i = 0; blocks_array[i] != NULL; i++) {
        if (i == nro_bloque_logico) {
            resultado = atoi(blocks_array[i]);
            break;
        }
    }

    string_array_destroy(blocks_array);
    config_destroy(metadata);
    free(path);
    return resultado;
}

int calcular_numero_hardlink(char* path_file_tag){
	struct stat file_stat;
	if (stat(path_file_tag, &file_stat) != 0) {
		log_error(logger, "No se pudo obtener la información del archivo: %s", path_file_tag);
		return -1;
	}
	return file_stat.st_nlink;
}

int escribir_en_bloque(const char* contenido, const char* path_logico, int offset) {
    //retardo_acceso_disco
	usleep(config->retardo_acceso_bloque * 1000);
	if (!contenido || !path_logico || offset < 0) return -1;

	size_t len = strlen(contenido);

	FILE* archivo = fopen(path_logico, "r+b");
	if (archivo == NULL) {
		log_error(logger, "Error al abrir el archivo lógico: %s", path_logico);
		return -1;
	}

	int fd = fileno(archivo);
	if (fd < 0) { log_error(logger, "fileno falló en: %s", path_logico); fclose(archivo); return -1; }

	off_t required_size = offset + (off_t)len;
	struct stat st;
	if (fstat(fd, &st) != 0) { log_error(logger, "fstat falló en: %s", path_logico); fclose(archivo); return -1; }
	if (st.st_size < required_size) { if (ftruncate(fd, required_size) != 0) { log_error(logger, "ftruncate falló en: %s", path_logico); fclose(archivo); return -1; } }

	char* map = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, offset);
	if (map == MAP_FAILED) { log_error(logger, "mmap falló en: %s", path_logico); fclose(archivo); return -1; }

	memcpy(map, contenido, len);

	if (msync(map, len, MS_SYNC) != 0) { log_warning(logger, "msync falló en: %s", path_logico); }

	munmap(map, len);
	fclose(archivo);
	return 0;
}

char* leer_de_bloque(const char* path_logico, int offset, int length) {
    //retardo_acceso_disco
	usleep(config->retardo_acceso_bloque * 1000);
	if (!path_logico || offset < 0 || length <= 0) return NULL;

	FILE* archivo = fopen(path_logico, "rb");
	if (archivo == NULL) { log_error(logger, "Error al abrir para lectura: %s", path_logico); return NULL; }
	int fd = fileno(archivo);
	if (fd < 0) { fclose(archivo); return NULL; }

	struct stat st;
	if (fstat(fd, &st) != 0) { fclose(archivo); return NULL; }
	if (offset + length > st.st_size) {
		if (offset >= st.st_size) { fclose(archivo); return NULL; }
		length = st.st_size - offset;
	}

	long page_size = sysconf(_SC_PAGESIZE);
	off_t aligned_offset = offset - (offset % page_size);
	off_t offset_diff = offset - aligned_offset;
	size_t map_len = offset_diff + length;

	void* map = mmap(NULL, map_len, PROT_READ, MAP_SHARED, fd, aligned_offset);
	if (map == MAP_FAILED) { log_error(logger, "mmap lectura falló en: %s", path_logico); fclose(archivo); return NULL; }

	char* buffer = malloc(length + 1);
	if (!buffer) { munmap(map, map_len); fclose(archivo); return NULL; }

	memcpy(buffer, (char*)map + offset_diff, length);
	buffer[length] = '\0';

	munmap(map, map_len);
	fclose(archivo);
	return buffer;
}

void enviar_contenido(int fd, char* contenido) {
	if (!contenido) return;
	uint32_t len = strlen(contenido);
	t_buffer* buffer = buffer_create(sizeof(uint32_t) + len);
	buffer_add_string(buffer, len, contenido);
	crear_y_enviar_paquete(fd, LECTURA_BLOQUE, buffer, logger);
}

// Crea un hard link temp -> new_physical en el mismo dir y luego renombra temp a logical_path.
int relink_logical_atomic(const char* logical_path, const char* new_physical_path) {
    if (!logical_path || !new_physical_path) { errno = EINVAL; return -1; }

    // Derivar directorio destino del logical
    char* logical_dup = strdup(logical_path);
    if (!logical_dup) return -1;

    char* dir = logical_dup;
    char* base = strrchr(logical_dup, '/');
    if (!base) { free(logical_dup); errno = EINVAL; return -1; }
    *base = '\0';  // ahora 'dir' es el directorio

    // temp en MISMO directorio para garantizar misma FS y atomicidad del rename
    char tmpname[PATH_MAX];
    snprintf(tmpname, sizeof(tmpname), "%s/.relink.%ld.%d.tmp", dir, (long)time(NULL), getpid());

    // 1) crear hardlink temporal al nuevo físico
    if (link(new_physical_path, tmpname) == -1) {
        int e = errno;
        free(logical_dup);
        errno = e;
        return -1;
    }

    // 2) renombrar temp -> logical (ATÓMICO; reemplaza si existe)
    if (rename(tmpname, logical_path) == -1) {
        int e = errno;
        // limpiar el temp si falló
        unlink(tmpname);
        free(logical_dup);
        errno = e;
        return -1;
    }

    free(logical_dup);
    return 0;
}
