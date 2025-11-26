#include "generales.h"

void liberar_lectura(t_read* r) {
    if (r == NULL) return;
    free(r->file_name);
    free(r->tag_name);
    free(r->contenido);
    free(r);
}