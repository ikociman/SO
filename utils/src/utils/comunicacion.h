#ifndef COMUNICACION_H
#define COMUNICACION_H

#include <commons/log.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <netdb.h>
#include "opcode.h"
#include "utiles.h"

typedef struct {
    uint32_t size; // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

typedef struct{
    t_opcode codigo_operacion;
    t_buffer* buffer;
} t_paquete;

// Funciones cliente-servidor
int conectar_a_servidor(char* ip, int puerto); // Nos retorna el FD del cliente
int iniciar_servidor(int puerto); // Nos retorna el FD
void cerrar_servidor(int socket_servidor); // Cierra el servidor y libera recursos
int obtener_fd_cliente(int socket_servidor); // Si soy el servidor utilzo esto para obtener el FD del cleinte
t_opcode recibir_opcode(int fd); // Con esto solo obtenemos el opcode
int enviar_opcode(int fd, t_opcode opcode); // Enciar cualquier opcode
int responder_ok(int fd); // Atencion, esto solo envia el OPCODE! del otro lado solo esperas un int32_t con opcode y nada mas!
int responder_error(int fd); // Atencion, esto solo envia el OPCODE! del otro lado solo esperas un int32_t con opcode y nada mas!
bool verifiacion_envio(int bytes, int fd, bool show_error, t_log* logger); //Verificar si se enviaron los bytes
t_buffer* recibir_buffer(int fd,  t_log* logger, bool show_error);

// Funciones para manejo de buffer
t_buffer *buffer_create(uint32_t size);
void buffer_destroy(t_buffer *buffer);

// Funciones para agregar datos al buffer
void buffer_add(t_buffer *buffer, void *data, uint32_t size);
void buffer_add_uint32(t_buffer *buffer, uint32_t data);
void buffer_add_uint8(t_buffer *buffer, uint8_t data);
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string);
void buffer_add_int(t_buffer* buffer, int data);
void buffer_add_motivo(t_buffer* buffer, t_motivo_finalizacion data);

// Funciones para leer datos del buffer
void buffer_read(t_buffer *buffer, void *data, uint32_t size);
uint32_t buffer_read_uint32(t_buffer *buffer);
uint8_t buffer_read_uint8(t_buffer *buffer);
int buffer_read_int(t_buffer *buffer);
char *buffer_read_string(t_buffer *buffer, uint32_t *length);
t_motivo_finalizacion buffer_read_motivo(t_buffer *buffer);

// Funciones para manejo de paquetes
void procesar_paquete(t_paquete *paquete);
t_paquete* crear_contexto_ejemplo(void);

// Funciones para empaquetado
t_paquete* crear_paquete(t_opcode opcode, t_buffer* buffer); // Vinculacion de OPCODE a buffer, dando como resultado el paquete
void* serializar_paquete(t_paquete* paquete); // [codigo_operacion][size][stream/buffer] -> asi queda empaquetado
int enviar_paquete(int fd, t_paquete* paquete);
void eliminar_paquete(t_paquete* paquete);
void crear_y_enviar_paquete(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger);
bool crear_y_enviar_paquete_response(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger);

//Funcion handshake
void handshake(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger);
void confrimar_handshake(int fd);

#endif // COMUNICACION_H
