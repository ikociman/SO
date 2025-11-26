#ifndef CONTEXTOS_H
#define CONTEXTOS_H

#include "includes.h"

// Serialziado del contexto inicial al enviar handshake
t_buffer* contexto_dispatch(int pid, char* path, int pc);
t_read* get_contexto_read(int fd);
t_buffer* crear_contexto_read(t_read* lectura);

#endif // CONFIG_H
