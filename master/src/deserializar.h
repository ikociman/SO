#ifndef DESERIALIZAR_H
#define DESERIALIZAR_H

#include "includes.h"

t_query_handshake* deserializar_query_handshake(t_buffer* buffer);
t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer);

#endif // DESERIALIZAR_H