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
