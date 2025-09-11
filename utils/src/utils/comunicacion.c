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
        detener_ejecucion("Error al crear socket conectar_a_servidor().");
    }    
    if (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) != 0) {
        close(socket_cliente);
        freeaddrinfo(server_info);
        detener_ejecucion("Error en connexion con servidor: connect() en conectar_a_servidor().");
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
        detener_ejecucion("No se pudo asociar el puerto a la IP.");
    }    
    if (listen(socket_servidor, SOMAXCONN) != 0) {
        detener_ejecucion("No se esta escuchando mediante el puerto socket.");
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

int recibir_opcode(int socket_cliente){
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int32_t), MSG_WAITALL) > 0){
		return cod_op;
    }else{
		close(socket_cliente);
		return -1;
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

int responder_ok(int fd){
    int32_t opcode = OK;
    return send(fd, &opcode, sizeof(int32_t), 0);
}

int responder_error(int fd){
    int32_t opcode = ERROR;
    return send(fd, &opcode, sizeof(int32_t), 0);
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

void buffer_destroy(t_buffer *buffer) {
    if (buffer) {
        free(buffer->stream);
        free(buffer);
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
