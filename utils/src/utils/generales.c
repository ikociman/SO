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

char* motivo_to_string(t_motivo_finalizacion motivo){
    switch(motivo) {
        case FINALIZACION_SUCCESS: return "SUCCESS";
        case ERROR_FILE_INEXISTENTE: return "FILE_INEXISTENTE";
        case ERROR_TAG_INEXISTENTE: return "TAG_INEXISTENTE";
        case ERROR_FILE_PREEXISTENTE: return "FILE_PREEXISTENTE";
        case ERROR_TAG_PREEXISTENTE: return "TAG_PREEXISTENTE";
        case ERROR_ESPACIO_INSUFICIENTE: return "ESPACIO_INSUFICIENTE";
        case ERROR_ESCRITURA_NO_PERMITIDA: return "ESCRITURA_NO_PERMITIDA";
        case ERROR_FUERA_DE_LIMITE: return "FUERA_DE_LIMITE";
        case ERROR_DESCONEXION_WORKER: return "DESCONEXION_WORKER";
        case ERROR_ARCHIVO_QUERY: return "ERROR_ARCHIVO_QUERY";
        case ERROR_PARSE_QUERY: return "ERROR_PARSE_QUERY";
        default: return "ERROR_DESCONOCIDO";
    }
}