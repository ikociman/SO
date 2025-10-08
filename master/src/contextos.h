#ifndef CONTEXTOS_H
#define CONTEXTOS_H

#include "includes.h"

// Serialziado del contexto inicial al enviar handshake
t_buffer* contexto_dispatch(int pid, char* path, int pc);

#endif // CONFIG_H
