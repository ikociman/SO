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
    if (!file) return -1;

    char* path = obtener_path_file(file);
    t_config* metadata = obtener_metadata_congfig(path);
    if (!metadata) { free(path); return -1; }

    char** blocks = config_get_array_value(metadata, "BLOCKS");
    int count = 0;
    if (blocks) {
        while (blocks[count]) count++;
    }
    log_debug(logger, "actualizar_bloque_en_metadata: bloques_count=%d", count);

    // Si la lista está vacía, sólo aceptamos indice 0 (primer bloque)
    if (count == 0) {
        if (nro_bloque_logico != 0) {
            log_debug(logger, "actualizar_bloque_en_metadata: intento de actualizar bloque lógico %d en metadata vacía", nro_bloque_logico);
            if (blocks) string_array_destroy(blocks);
            config_destroy(metadata);
            free(path);
            return -1;
        }
        // Construir BLOCKS con el nuevo bloque como único elemento
        char buf[32]; snprintf(buf, sizeof(buf), "%d", nuevo_bloque_fisico);
        char* new_blocks = strdup(buf);
        // se espera formato en config como "[x]"
        char* formatted = malloc(strlen(new_blocks) + 3);
        sprintf(formatted, "[%s]", new_blocks);
        config_set_value(metadata, "BLOCKS", formatted);

        // Reconstruir estructura meta y persistir con metadata_write_atomic
        t_metadata meta;
        meta.tamanio = config_get_int_value(metadata, "TAMANIO");
        meta.bloques_count = 1;
        meta.bloques = malloc(sizeof(int));
        meta.bloques[0] = nuevo_bloque_fisico;
        char* estado = config_get_string_value(metadata, "ESTADO");
        meta.estado = estado ? strdup(estado) : strdup("");

        int rc = metadata_write_atomic(path, &meta);

        free(formatted);
        free(new_blocks);
        if (meta.bloques) free(meta.bloques);
        if (meta.estado) free(meta.estado);
        if (blocks) string_array_destroy(blocks);
        config_destroy(metadata);
        free(path);

        log_debug(logger, "rc: %d", rc);
        return rc;
    }

    // Validar rango
    if (nro_bloque_logico < 0 || nro_bloque_logico >= count) {
        log_debug(logger, "actualizar_bloque_en_metadata: intento de actualizar bloque lógico %d fuera de rango (0..%d)", nro_bloque_logico, count - 1);
        if (blocks) string_array_destroy(blocks);
        config_destroy(metadata);
        free(path);
        return -1;
    }

    // Actualizar el elemento en la posición indicada
    // Construir nuevo array de strings para persistir
    char** new_array = malloc(sizeof(char*) * (count + 1)); // +1 para NULL
    for (int i = 0; i < count; i++) {
        if (i == nro_bloque_logico) {
            char tmp[32]; snprintf(tmp, sizeof(tmp), "%d", nuevo_bloque_fisico);
            new_array[i] = strdup(tmp);
        } else {
            new_array[i] = strdup(blocks[i]);
        }
    }
    new_array[count] = NULL;

    // Convertir a string formateada [a,b,c]
    int needed = 2; // [ ]
    for (int i = 0; i < count; i++) needed += strlen(new_array[i]) + 1;
    char* new_blocks = malloc(needed + 1);
    char* p = new_blocks; *p++ = '[';
    for (int i = 0; i < count; i++) {
        int w = sprintf(p, "%s", new_array[i]); p += w;
        if (i != count - 1) *p++ = ',';
    }
    *p++ = ']'; *p = '\0';

    config_set_value(metadata, "BLOCKS", new_blocks);

    // Reconstruir t_metadata y persistir
    t_metadata meta;
    meta.tamanio = config_get_int_value(metadata, "TAMANIO");
    meta.bloques_count = count;
    meta.bloques = malloc(sizeof(int) * count);
    for (int i = 0; i < count; i++) meta.bloques[i] = atoi(new_array[i]);
    char* estado = config_get_string_value(metadata, "ESTADO");
    meta.estado = estado ? strdup(estado) : strdup("");

    int rc = metadata_write_atomic(path, &meta);

    // limpieza
    for (int i = 0; i < count; i++) free(new_array[i]);
    free(new_array);
    free(new_blocks);
    if (meta.bloques) free(meta.bloques);
    if (meta.estado) free(meta.estado);
    if (blocks) string_array_destroy(blocks);
    config_destroy(metadata);
    free(path);
    return rc;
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


