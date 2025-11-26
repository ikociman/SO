#ifndef GENERAL_H
#define GENERAL_H

#include <commons/error.h>
#include <stdlib.h>
#include "opcode.h"

// Funciones generales
void detener_ejecucion(char* mensaje);
char* motivo_to_string(t_motivo_finalizacion motivo);

#endif // GENERAL_H