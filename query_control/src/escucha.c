#include "escucha.h"

void escucha(int fd) {    
    bool loop = true;  
    while (loop) {
        t_opcode opcode = recibir_opcode(fd);
        switch (opcode) {
            case OK:{
                    // No hago nada, probablemente ni se use el OK
                }
                break;
            default:{
                    loop = false;
                    log_info(logger, "## Query Finalizada - Conexión cerrada por Master");
                }
        }
    }
}