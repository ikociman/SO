#ifndef UTILES_H
#define UTILES_H

#include <commons/string.h>
#include <unistd.h>
#include "generales.h"
#include "opcode.h"
#include "comunicacion.h"
#include "estructuras_comunicacion.h"
#include <commons/config.h>
#include <commons/log.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/stat.h>
#include <commons/bitarray.h>
#include <commons/crypto.h>  
#include <sys/mman.h>
#include <errno.h>

int asprintf(char **restrict strp, const char *restrict fmt, ...);

#endif
