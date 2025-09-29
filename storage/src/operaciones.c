#include "operaciones.h"

void parsear_operacion(t_worker_handshake* id_worker, int socket_worker){

    while(1){
        t_opcode opcode = recibir_opcode(socket_worker);

        switch (opcode)
        {
        case CREAR_FILE:
            
            break;
        default:

            break;
        }
    }

}