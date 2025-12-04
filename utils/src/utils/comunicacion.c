#include "comunicacion.h"
#include <unistd.h>


int conectar_a_servidor(char* ip, int puerto) {
    struct addrinfo hints, *server_info;    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;    
    getaddrinfo(ip, string_itoa(puerto), &hints, &server_info);    
    int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);
    if (socket_cliente == -1) {
        freeaddrinfo(server_info);
        detener_ejecucion("Error al crear socket conectar_a_servidor()");
    }    
    if (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) != 0) {
        close(socket_cliente);
        freeaddrinfo(server_info);
        detener_ejecucion("Error en connexion con servidor: connect() en conectar_a_servidor()");
    }    
    freeaddrinfo(server_info);
    return socket_cliente;
}

int iniciar_servidor(int puerto) {
    struct addrinfo hints, *servinfo;    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;    
    getaddrinfo(NULL, string_itoa(puerto), &hints, &servinfo);    
    int socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);   
    int activado = 1;
    setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &activado, sizeof(activado));    
    if (bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen) != 0) {
        close(socket_servidor);
        freeaddrinfo(servinfo);
        detener_ejecucion("No se pudo asociar el puerto a la IP");
    }    
    if (listen(socket_servidor, SOMAXCONN) != 0) {
        detener_ejecucion("No se esta escuchando mediante el puerto socket");
    }    
    freeaddrinfo(servinfo);    
    return socket_servidor;
}

void cerrar_servidor(int socket_servidor) {
    if (socket_servidor != -1) {
        close(socket_servidor);
    }
}

// Funcion que utilizamos cuando se conecta un cliente
int obtener_fd_cliente(int socket_servidor) {
    struct sockaddr_in dir_cliente;
    socklen_t tam_direccion = sizeof(struct sockaddr_in);    
    int socket_cliente = accept(socket_servidor, (void*)&dir_cliente, &tam_direccion); 
    if (socket_cliente <= 0) {
        detener_ejecucion("Se fallo al obtener File descriptor de cliente : obtener_fd_cliente()");
    }     
    return socket_cliente;
}

t_opcode recibir_opcode(int fd){
	t_opcode cod_op;
	if(recv(fd, &cod_op, sizeof(t_opcode), MSG_WAITALL) > 0){
		return cod_op;
    }else{
		close(fd);
		return ERROR;
	}
}

t_buffer* recibir_buffer(int fd,  t_log* logger, bool show_error){
    t_buffer* buffer = malloc(sizeof(t_buffer));
    int size = recv(fd, &buffer->size, sizeof(uint32_t), MSG_WAITALL);
    buffer->stream = malloc(buffer->size);
    int stream = recv(fd, buffer->stream, buffer->size, MSG_WAITALL);
    buffer->offset = 0;
    if (size == -1 || stream == -1){
        if(show_error){
            log_error(logger, "No se recibio correctamente el buffer del cliente");
        }
        buffer->stream = (void *)-1;
    }
    return buffer;
}

int enviar_opcode(int fd, t_opcode opcode){
    t_opcode op = opcode;
    return send(fd, &op, sizeof(t_opcode), 0);
}

int responder_ok(int fd){
    return enviar_opcode(fd, OK);
}

int responder_error(int fd){
    return enviar_opcode(fd, ERROR);
}

bool verifiacion_envio(int bytes, int fd, bool show_error, t_log* logger){
    if(bytes<=0){
        if(show_error){
            log_error(logger, "No se envio correctamente el mensaje");
        }
        return false;
    }else{
        return true;
    }
}

// Función para crear Buffer Inicial
t_buffer *buffer_create(uint32_t size){
    t_buffer *buffer = malloc(sizeof(t_buffer));
    buffer->size = size;
    buffer->offset = 0;
    buffer->stream = malloc(size);
    return buffer;
}

// Agregar parametros al Buffer para enviar por SOCKET
void buffer_add(t_buffer *buffer, void *data, uint32_t size){
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
}

void buffer_add_uint32(t_buffer *buffer, uint32_t data){
    buffer_add(buffer, &data, sizeof(uint32_t));
}

void buffer_add_string(t_buffer *buffer, uint32_t length, char *string){
    buffer_add_uint32(buffer, length);
    buffer_add(buffer, string, length);
}

void buffer_add_int(t_buffer* buffer, int data){
    buffer_add(buffer, &data, sizeof(int));
}

void buffer_add_motivo(t_buffer* buffer, t_motivo_finalizacion data){
    buffer_add(buffer, &data, sizeof(t_motivo_finalizacion));
}

void buffer_add_uint8(t_buffer *buffer, uint8_t data){
    buffer_add(buffer, &data, sizeof(uint8_t));
}

// Lecturas del buffer, en el momento que recibimos por SOCKET

void buffer_read(t_buffer *buffer, void *data, uint32_t size){
    memcpy(data, buffer->stream + buffer->offset, size);
    buffer->offset += size;
}

uint32_t buffer_read_uint32(t_buffer *buffer){
    uint32_t data;
    buffer_read(buffer, &data, sizeof(uint32_t));
    return data;
}

uint8_t buffer_read_uint8(t_buffer *buffer){
    uint8_t data;
    buffer_read(buffer, &data, sizeof(uint8_t));
    return data;
}

t_motivo_finalizacion buffer_read_motivo(t_buffer *buffer){
    t_motivo_finalizacion data;
    buffer_read(buffer, &data, sizeof(t_motivo_finalizacion));
    return data;
}

char *buffer_read_string(t_buffer *buffer, uint32_t *length){
    *length = buffer_read_uint32(buffer);
    char *string = malloc(*length + 1);
    buffer_read(buffer, string, *length);
    string[*length] = '\0';
    *length += 1;
    return string;
}

int buffer_read_int(t_buffer* buffer){
    int data;
    buffer_read(buffer, &data, sizeof(int));
    return data;
}

void buffer_destroy(t_buffer *buffer) {
    if (buffer) {
        free(buffer->stream);
        free(buffer);
    }
}

t_paquete* crear_paquete(t_opcode opcode, t_buffer* buffer){
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = opcode;
	paquete->buffer = buffer;
	return paquete;
}

void* serializar_paquete(t_paquete* paquete){ // [codigo_operacion][size][stream]
    void* a_enviar = malloc(paquete->buffer->size + sizeof(int) + sizeof(uint32_t));
    int offset = 0;
    memcpy(a_enviar + offset, &(paquete->codigo_operacion), sizeof(t_opcode));
    offset += sizeof(int);
    memcpy(a_enviar + offset, &(paquete->buffer->size), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(a_enviar + offset, paquete->buffer->stream, paquete->buffer->size);
    return a_enviar;
}

int enviar_paquete(int fd, t_paquete* paquete){
	void* paquete_serializado = serializar_paquete(paquete);
	int bytes_enviados = send(fd, paquete_serializado, paquete->buffer->size + sizeof(int) + sizeof(uint32_t), 0);
	free(paquete_serializado);
	return bytes_enviados;
}

void crear_y_enviar_paquete(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger){
    t_paquete* paquete = crear_paquete(opcode, buffer);
    if (!verifiacion_envio(enviar_paquete(fd, paquete), fd, false, logger)) {
        eliminar_paquete(paquete); // Al eliminar paquete se elimina el buffer tambien 
        detener_ejecucion("No se pudo enviar Handshake inicial a Master");
    }
    eliminar_paquete(paquete); // Al eliminar paquete se elimina el buffer tambien 
}

bool crear_y_enviar_paquete_response(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger){
    t_paquete* paquete = crear_paquete(opcode, buffer);
    if (!verifiacion_envio(enviar_paquete(fd, paquete), fd, false, logger)) {
        eliminar_paquete(paquete); // Al eliminar paquete se elimina el buffer tambien 
        return false;
    }
    eliminar_paquete(paquete); // Al eliminar paquete se elimina el buffer tambien 
    return true;
}

void eliminar_paquete(t_paquete* paquete){
	buffer_destroy(paquete->buffer);
	free(paquete);
}

// Funciones de Handshake
void handshake(int fd, t_opcode opcode, t_buffer* buffer, t_log *logger){
    // Esta funcion elimina automaticamente buffer y paquete, tambien controla errores
    crear_y_enviar_paquete(fd, opcode, buffer, logger);
    confrimar_handshake(fd);
}

void confrimar_handshake(int fd){
    if(recibir_opcode(fd)!=OK){
        detener_ejecucion("Handshake rechazado");
    }
}

// Ejemplos
void procesar_paquete(t_paquete *paquete) {
    // Resetear el offset del buffer para leer desde el inicio
    paquete->buffer->offset = 0;
    
    switch(paquete->codigo_operacion) {
        case HANDSHAKE:
            printf("Procesando HANDSHAKE...\n");
            
            // Leer el primer uint32_t (debería ser 9 en tu ejemplo)
            uint32_t numero = buffer_read_uint32(paquete->buffer);
            printf("Número leído: %u\n", numero);
            
            // Leer el string (debería ser "Hola" en tu ejemplo)
            uint32_t length;
            char *mensaje = buffer_read_string(paquete->buffer, &length);
            printf("Mensaje leído: %s (longitud: %u)\n", mensaje, length);
            
            // Liberar memoria del string
            free(mensaje);
            break;
            
        default:
            printf("Código de operación desconocido: %u\n", paquete->codigo_operacion);
            break;
    }
}

t_paquete* crear_contexto_ejemplo(){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    t_buffer* buffer = buffer_create(
        sizeof(uint32_t)+
        sizeof(uint32_t)+
        4
    );
    paquete->codigo_operacion = HANDSHAKE;
    paquete->buffer = buffer;
    buffer_add_uint32(paquete->buffer, 9);
    buffer_add_string(paquete->buffer, 4, "Hola");
    return paquete;
}


