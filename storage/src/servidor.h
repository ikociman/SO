#ifndef SERVIDOR_H
#define SERVIDOR_H

#include "includes.h"

void* hilo_escucha(void* arg);

void* hilo_cliente(void* arg);

int enviar_tamanio_bloque(int fd);

t_buffer* crear_contexto_error(t_motivo_finalizacion motivo);

void enviar_error(int fd, t_motivo_finalizacion motivo);

#endif // SERVIDOR_H