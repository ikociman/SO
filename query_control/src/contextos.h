#ifndef CONTEXTOS_H
#define CONTEXTOS_H

#include "includes.h"

// Serialziado del contexto inicial al enviar handshake
t_buffer* contexto_primer_conexion_con_master(char* path_query, int prioridad);
t_read* get_contexto_read(int fd);
char* get_contexto_error(int fd);

#endif // CONFIG_H
