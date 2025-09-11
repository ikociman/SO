#ifndef DESERIALIZAR_H
#define DESERIALIZAR_H

#include "includes.h"

t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer);
int enviar_paquete(t_paquete* paquete, int socket_servidor);

#endif // DESERIALIZAR_H