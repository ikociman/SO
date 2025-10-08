#ifndef OPERACIONES_H
#define CONFOPERACIONES_H

#include "includes.h"

void parsear_operacion(t_worker_handshake* id_worker, int fd);

void crear_file(t_worker_handshake* id_worker, int fd, t_file* file);
void truncar_file(t_worker_handshake* id_worker, int fd, t_truncar_file* truncar_file);
void crear_copia(t_worker_handshake* id_worker, int fd, t_tag_file* tag_file);
void commit_file_tag(t_worker_handshake* id_worker, int fd, t_file* file);
void escribir_bloque(t_worker_handshake* id_worker, int fd, t_write_bloque* write_bloque);
void leer_bloque(t_worker_handshake* id_worker, int fd, t_read_bloque* read_bloque);
void eliminar_tag_file(t_worker_handshake* id_worker, int fd, t_file* file);

#endif