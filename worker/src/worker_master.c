#include <worker.h>
#include <includes.h>

bool conectar_a_master(void) {
    log_info(logger, "Conectando a Master...");
    
    fd_master = conectar_a_servidor(config->ip_master, config->puerto_master);
    if (fd_master == -1) {
        log_error(logger, "Error conectando a Master");
        return false;
    }
    
    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %d", 
             config->ip_master, config->puerto_master);
    
    // Enviar identificación de Worker
    t_buffer* buffer = buffer_create(0);
    buffer_add_string(buffer, strlen(worker_id) + 1, worker_id);
    t_paquete* paquete = crear_paquete(WORKER, buffer);
    
    if (enviar_paquete(fd_master, paquete) <= 0) {
        log_error(logger, "Error enviando identificación a Master");
        free(paquete);
        return false;
    }
    
    free(paquete);
    log_info(logger, "## Se conecta el Worker %s", worker_id);
    
    return true;
}

void atender_master(void){
     while (worker_activo) {
        t_opcode opcode = recibir_opcode(fd_master);
        
        if (opcode == -1) {
            log_info(logger, "Master se desconectó");
            worker_activo = false;
            break;
        }
    }}

void desconectar_de_master(void) {
    if (fd_master != -1) {
        log_info(logger, "Desconectando de Master...");
        close(fd_master);
        fd_master = -1;
    }
}