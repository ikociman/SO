#include <utils/utiles.h>
#include <netdb.h>
#include <sys/socket.h>

//============================== DEFINICIONES ==============================
// Config keys
#define IP_MASTER "IP_MASTER"
#define PUERTO_MASTER "PUERTO_MASTER"
#define LOG_LEVEL "LOG_LEVEL"

//============================== VARIABLES GLOBALES ==============================
t_log *logger;
t_config *config;
char *ip_master;
int puerto_master;
int socket_master;

//============================== PROTOTIPOS ==============================
bool loadQueryControlConf(char *path);
int enviar_paquete(t_paquete* paquete, int socket_servidor);
void enviar_handshake_query(char* path_query, int prioridad);
void escuchar_respuestas_master(void);
void cleanup_and_exit(int exit_code);

//============================== FUNCIONES ==============================

bool loadQueryControlConf(char *path)
{
    config = config_create(path);
    if (config == NULL) {
        fprintf(stderr, "Error: No se pudo crear la configuración desde %s\n", path);
        return false;
    }

    if (!config_has_property(config, IP_MASTER) ||
        !config_has_property(config, PUERTO_MASTER) ||
        !config_has_property(config, LOG_LEVEL))
    {
        fprintf(stderr, "Error: Faltan propiedades requeridas en el archivo de configuración\n");
        return false;
    }

    ip_master = config_get_string_value(config, IP_MASTER);
    puerto_master = config_get_int_value(config, PUERTO_MASTER);
    return true;
}

int enviar_paquete(t_paquete* paquete, int socket_servidor) {
    int bytes_enviados = 0;
    
    // Enviar opcode
    bytes_enviados += send(socket_servidor, &(paquete->codigo_operacion), sizeof(uint32_t), 0);
    
    // Enviar tamaño del buffer
    bytes_enviados += send(socket_servidor, &(paquete->buffer->size), sizeof(uint32_t), 0);
    
    // Enviar el contenido del buffer
    bytes_enviados += send(socket_servidor, paquete->buffer->stream, paquete->buffer->size, 0);
    
    return bytes_enviados;
}

void enviar_handshake_query(char* path_query, int prioridad) {
    // Crear el handshake usando tu estructura t_query_handshake
    uint32_t path_length = strlen(path_query);
    
    // Calcular tamaño del buffer: 4 bytes (longitud del string) + path + 4 bytes (prioridad)
    uint32_t buffer_size = sizeof(uint32_t) + path_length + sizeof(int);
    
    // Crear buffer
    t_buffer* buffer = buffer_create(buffer_size);
    
    // Agregar datos al buffer
    buffer_add_string(buffer, path_length, path_query);
    buffer_add_int(buffer, prioridad);
    
    // Crear paquete
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = QUERY_CONTROL;
    paquete->buffer = buffer;
    
    // Enviar paquete al Master
    int bytes_enviados = enviar_paquete(paquete, socket_master);
    if (!verifiacion_envio(bytes_enviados, socket_master, true, logger)) {
        log_error(logger, "Error al enviar handshake al Master");
        buffer_destroy(buffer);
        free(paquete);
        cleanup_and_exit(EXIT_FAILURE);
    }
    
    // LOG OBLIGATORIO - Envío de Query
    log_info(logger, "## Solicitud de ejecución de Query: %s, prioridad: %d", path_query, prioridad);
    
    // Cleanup del paquete
    buffer_destroy(buffer);
    free(paquete);
}

void escuchar_respuestas_master(void) {
    // Esperar confirmación y QUERY_ID del Master
    int respuesta_opcode = recibir_opcode(socket_master);

    if (respuesta_opcode == OK) {
        // Recibir buffer con QUERY_ID asignado
        t_buffer* buffer_respuesta = recibir_buffer(socket_master, logger, true);

        if (buffer_respuesta->stream != (void*)-1) {
            int query_id = buffer_read_int(buffer_respuesta);
            log_info(logger, "Master asignó QUERY_ID: %d para esta Query", query_id);
            buffer_destroy(buffer_respuesta);
        } else {
            log_error(logger, "Error al recibir QUERY_ID del Master");
            cleanup_and_exit(EXIT_FAILURE);
        }
    } else if (respuesta_opcode == ERROR) {
        log_error(logger, "Master rechazó la Query");
        cleanup_and_exit(EXIT_FAILURE);
    } else if (respuesta_opcode == -1) {
        log_error(logger, "Error de comunicación con Master");
        cleanup_and_exit(EXIT_FAILURE);
    }
    
    // Bucle principal para escuchar mensajes del Master
    log_info(logger, "Query registrada exitosamente. Esperando ejecución...");
    
    while (true) {
        int opcode = recibir_opcode(socket_master);
        
        if (opcode == -1) {
            log_info(logger, "## Query Finalizada - Conexión cerrada por Master");
            break;
        }
        
        switch (opcode) {
            // A IMPLEMENTAR
        }
    }
}

void cleanup_and_exit(int exit_code) {
    if (socket_master != -1) {
        close(socket_master);
    }
    if (config != NULL) {
        config_destroy(config);
    }
    if (logger != NULL) {
        log_destroy(logger);
    }
    exit(exit_code);
}

//============================== FUNCIÓN PRINCIPAL ==============================
int main(int argc, char *argv[])
{
    // 1. Validar argumentos
    if (argc != 4) {
        printf("Uso: %s [archivo_config] [archivo_query] [prioridad]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. Cargar configuración usando el path del primer argumento
    if (!loadQueryControlConf(argv[1])) {
        fprintf(stderr, "No se pudo cargar la configuración desde %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    // 3. Crear logger
    char* log_level_str = config_get_string_value(config, LOG_LEVEL);
    t_log_level log_level = log_level_from_string(log_level_str);
    
    logger = log_create("query_control.log", "QUERY_CONTROL", true, log_level);
    if (logger == NULL) {
        fprintf(stderr, "No se pudo crear el logger\n");
        config_destroy(config);
        return EXIT_FAILURE;
    }

    log_info(logger, "=== Query Control Iniciado ===");
    log_info(logger, "Archivo config: %s", argv[1]);
    log_info(logger, "Archivo query: %s", argv[2]);
    log_info(logger, "Prioridad: %s", argv[3]);

    // Conectarse al Master
    socket_master = conectar_a_servidor(ip_master, puerto_master);
    if (socket_master == -1) {
        log_error(logger, "No se pudo conectar al Master en %s:%d", ip_master, puerto_master);
        cleanup_and_exit(EXIT_FAILURE);
    }

    // LOG OBLIGATORIO - Conexión exitosa
    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %d", ip_master, puerto_master);

    // Enviar handshake con path_query y prioridad
    int prioridad = atoi(argv[3]);
    enviar_handshake_query(argv[2], prioridad);

    // Quedarse esperando mensajes del Master
    escuchar_respuestas_master();

    // Cleanup y finalización
    log_info(logger, "=== Query Control Finalizado ===");
    cleanup_and_exit(EXIT_SUCCESS);
}