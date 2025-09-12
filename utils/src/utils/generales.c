#include "generales.h"
#include "utiles.h"
#include <errno.h>

void detener_ejecucion(char* mensaje){
    // Si errno es 0 (Success), es un error lógico, no del sistema
    if (errno == 0) {
        printf("[[ERROR]] %s\n", mensaje);
    } else {
        error_show("%s | Posible error", mensaje);
    }
    exit(EXIT_FAILURE);
}
