#include "generales.h"
#include "utiles.h"

void detener_ejecucion(char* mensaje){
    error_show("%s", mensaje);
    abort();
}
