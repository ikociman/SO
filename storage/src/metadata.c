#include "metadata.h"

t_metadata* metadata_load(char* path_metadata) {
    t_config* cnf = config_create(path_metadata);
    if (!cnf) return NULL;

    t_metadata* meta = malloc(sizeof(t_metadata));
    meta->tamanio = config_get_int_value(cnf, "TAMANIO");

    char* blocks_str = config_get_string_value(cnf, "BLOCKS");

    char* trimmed = string_substring_from(blocks_str, 1); // Ignorar '['
    trimmed[strlen(trimmed)-1] = '\0'; // Ignorar ']'

    if (strlen(trimmed) == 0) {
        meta->bloques = NULL;
        meta->bloques_count = 0;
    } else {
        char** parts = string_split(trimmed, ",");
        int count = 0; while (parts[count]) count++;
        meta->bloques = malloc(sizeof(int) * count);
        meta->bloques_count = count;
        for (int i = 0; i < count; i++) {
            meta->bloques[i] = atoi(parts[i]);
        }
        string_array_destroy(parts);
    }

    char* estado = config_get_string_value(cnf, "ESTADO");
    meta->estado = estado ? strdup(estado) : strdup("");

    free(trimmed);
    free(blocks_str);
    config_destroy(cnf);
    return meta;
}

int metadata_write_atomic(char* dir_path, t_metadata* meta) {
    char* final_path = NULL;
    
    if (asprintf(&final_path, "%s/metadata.config", dir_path) < 0) {
        free(final_path);
        return -1;
    }

    FILE* metadata_file = fopen(final_path, "w");
    if (!metadata_file) {
        free(final_path);
        return -1;
    }
    
    fprintf(metadata_file, "TAMANIO=%d\n", meta->tamanio);
    fprintf(metadata_file, "BLOCKS=[");
    for (int i = 0; i < meta->bloques_count; i++) {
        fprintf(metadata_file, "%d", meta->bloques[i]);
        if (i + 1 < meta->bloques_count) fprintf(metadata_file, ",");
    }
    fprintf(metadata_file, "]\n");
    fprintf(metadata_file, "ESTADO=%s\n", meta->estado);
    
    free(final_path);
    fclose(metadata_file);
    return 0;
}

void metadata_free(t_metadata* meta) {
    if (!meta) return;
    if (meta->bloques) free(meta->bloques);
    if (meta->estado) free(meta->estado);
    free(meta);
}

int agregar_bloque_en_metadata(t_file* file, int nuevo_bloque_fisico) {
    if (!file) return -1;
    char* path = obtener_path_file(file);
    t_config* metadata = obtener_metadata_congfig(path);
    if (!metadata) { free(path); return -1; }

    // Obtener current blocks as array
    char** blocks = config_get_array_value(metadata, "BLOCKS");
    int count = 0;
    if (blocks) {
        while (blocks[count]) count++;
    }

    // Construir nueva cadena con el bloque añadido
    int needed = 2; // '[' and ']'
    for (int i = 0; i < count; i++) needed += strlen(blocks[i]) + 1;
    // espacio para nuevo numero
    char numbuf[32]; int nnum = snprintf(numbuf, sizeof(numbuf), "%d", nuevo_bloque_fisico);
    needed += nnum;

    char* new_blocks = malloc(needed + 1);
    if (!new_blocks) {
        if (blocks) string_array_destroy(blocks);
        config_destroy(metadata);
        free(path);
        return -1;
    }

    char* p = new_blocks; *p++ = '[';
    for (int i = 0; i < count; i++) {
        int w = sprintf(p, "%s", blocks[i]); p += w;
        *p++ = ',';
    }
    // añadir el nuevo
    int w = sprintf(p, "%d", nuevo_bloque_fisico); p += w;
    *p++ = ']'; *p = '\0';

    config_set_value(metadata, "BLOCKS", new_blocks);

    free(new_blocks);
    if (blocks) string_array_destroy(blocks);
    config_destroy(metadata);
    free(path);
    return 0;
}

int actualizar_bloque_en_metadata(t_file* file, int nro_bloque_logico, int nuevo_bloque_fisico) {
    if (!file) {log_debug(logger, "ERROR EN 120");return -1;}
    char* path = obtener_path_file(file);
    t_config* metadata = obtener_metadata_congfig(path);
    if (!metadata) { log_debug(logger, "ERROR EN 123");free(path); return -1; }

    char** blocks = config_get_array_value(metadata, "BLOCKS");
    if (!blocks) { log_debug(logger, "ERROR EN 126");config_destroy(metadata); free(path); return -1; }

    int count = 0; while (blocks[count]) count++;
    if (nro_bloque_logico < 0 || nro_bloque_logico > count) {
        log_debug(logger, "ERROR EN 130, fuera de rango nro_bloque_logico=%d, count=%d", nro_bloque_logico, count);
        string_array_destroy(blocks);
        config_destroy(metadata);
        free(path);
        return -1;
    }

    // Construir nueva representación
    int needed = 2; // [ ]
    for (int i = 0; i < count; i++) needed += strlen(blocks[i]) + 1;
    char* new_blocks = malloc(needed + 1);
    
    if (!new_blocks) {log_debug(logger, "ERROR EN 141"); string_array_destroy(blocks); config_destroy(metadata); free(path); return -1; }

    char* p = new_blocks; *p++ = '[';
    for (int i = 0; i < count; i++) {
        if (i == nro_bloque_logico) {
            int w = sprintf(p, "%d", nuevo_bloque_fisico); p += w;
        } else {
            int w = sprintf(p, "%s", blocks[i]); p += w;
        }
        if (i != count - 1) *p++ = ',';
    }
    *p++ = ']'; *p = '\0';

    config_set_value(metadata, "BLOCKS", new_blocks);

    free(new_blocks);
    string_array_destroy(blocks);
    config_destroy(metadata);
    free(path);
    return 0;
}

int actualizar_tamanio_en_metadata(t_file* file, int nuevo_tamanio) {
    if (!file) return -1;
    char* path = obtener_path_file(file);
    t_config* metadata = obtener_metadata_congfig(path);
    if (!metadata) { free(path); return -1; }

    char buf[32]; snprintf(buf, sizeof(buf), "%d", nuevo_tamanio);
    config_set_value(metadata, "TAMANIO", buf);

    // Reconstruir t_metadata y persistir
    t_metadata meta;
    meta.tamanio = nuevo_tamanio;

    char** blocks = config_get_array_value(metadata, "BLOCKS");
    if (!blocks) {
        meta.bloques = NULL; meta.bloques_count = 0;
    } else {
        int count = 0; while (blocks[count]) count++;
        meta.bloques_count = count;
        meta.bloques = malloc(sizeof(int) * count);
        for (int i = 0; i < count; i++) meta.bloques[i] = atoi(blocks[i]);
        string_array_destroy(blocks);
    }
    char* estado = config_get_string_value(metadata, "ESTADO");
    meta.estado = estado ? strdup(estado) : strdup("");

    int rc = metadata_write_atomic(path, &meta);

    if (meta.bloques) free(meta.bloques);
    if (meta.estado) free(meta.estado);
    config_destroy(metadata);
    free(path);
    return rc;
}


