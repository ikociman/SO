#ifndef SERVIDOR_H
#define SERVIDOR_H

#include "includes.h"

void* hilo_escucha(void* arg);

void* hilo_cliente(void* arg);

int enviar_tamanio_bloque(int fd);


#endif // SERVIDOR_H