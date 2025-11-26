#include "escucha.h"

void escucha(int fd) {    
    bool loop = true;  
    while (loop) {
        t_opcode opcode = recibir_opcode(fd);
        switch (opcode) {
            case LECTURA:{
                    t_read* lectura = get_contexto_read(fd);
                    log_info(logger, "## Lectura realizada: File %s:%s, contenido: %s",lectura->file_name,lectura->tag_name,lectura->contenido);
                    liberar_lectura(lectura);
                }
                break;
            case QUERY_FINALIZADA_SUCCESS:{
                    loop = false;
                    log_info(logger, "## Query Finalizada - SUCCESS");
                }
                break;
            case QUERY_FINALIZADA_ERROR:{
                    loop = false;
                    log_info(logger, "## Query Finalizada - %s", get_contexto_error(fd));
                }
                break;
            default:{
                    loop = false;
                    log_info(logger, "## Query Finalizada - Conexión cerrada por Master");
                }
        }
    }
}