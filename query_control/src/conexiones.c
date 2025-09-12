#include "conexiones.h"

int conectar_con_master(char* path_query, int prioridad){
    int fd_master = conectar_a_servidor(config->ip, config->puerto);
    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %d", config->ip, config->puerto);
    t_buffer* buffer = contexto_primer_conexion_con_master(path_query, prioridad);
    // Esta funcion elimina automaticamente buffer y paquete, tambien controla errores
    handshake(fd_master, QUERY_CONTROL, buffer, logger);
    // LOG OBLIGATORIO - Envío de Query
    log_info(logger, "## Solicitud de ejecución de Query: %s, prioridad: %d", path_query, prioridad);
    return fd_master;
}