#ifndef DESERIALIZAR_H
#define DESERIALIZAR_H

#include "includes.h"

t_worker_handshake* deserializar_worker_handshake(t_buffer* buffer);
t_file* deserializar_file(t_buffer* buffer);
t_truncar_file* deserializar_truncar_file(t_buffer* buffer);
t_tag_file* deserializar_tag_file(t_buffer* buffer);
t_write_bloque* deserializar_write_file(t_buffer* buffer);
t_read_bloque* deserializar_read_bloque(t_buffer* buffer);

void liberar_file(t_file* file);

#endif // DESERIALIZAR_H