#ifndef CONTEXTOS_H
#define CONTEXTOS_H

#include "includes.h"

// Serialziado del contexto inicial al enviar handshake
t_buffer* contexto_dispatch(int pid, char* path, int pc);
t_read* get_contexto_read(int fd);
t_buffer* crear_contexto_read(t_read* lectura);
t_buffer* crear_contexto_error(t_motivo_finalizacion motivo);
void enviar_error(int fd, t_motivo_finalizacion motivo);
t_motivo_finalizacion get_contexto_error(int fd);

#endif // CONFIG_H
