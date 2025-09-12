
#include <utils/utiles.h>
#include <netdb.h>
#include <sys/socket.h>
#include <config.h>
#include <worker.h>


int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Uso: %s <archivo_config> <worker_id>\n", argv[0]);
        return 1;
    }
    load_configs(argv[1]);
    //inicializar_worker(argv[1], argv[2]);
    worker_id = argv[2];
    // Worker->storage
    conectar_a_storage();
    
    // Worker->Master
    conectar_a_master();
    
     while (true) {
        t_opcode opcode = recibir_opcode(fd_master);
        
        switch (opcode) {
            default:
                log_warning(logger, "Opcode desconocido: %d", opcode);
        }
    }

    procesar_queries_del_master();
    
    return 0;
}
