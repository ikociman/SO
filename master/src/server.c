#include "server.h"

void* hilo_escucha(void* arg){
    int fd = (int)(intptr_t)arg;
    bool so_sucks = true;
    while(so_sucks){
        /*
        int fd_cliente = obtener_fd_cliente(fd);
        //pthread_t cliente;
        t_opcode opcode = recibir_opcode(fd_cliente);
        t_buffer* buffer = recibir_buffer(fd_cliente, logger, config->show_errors);
        deserializar_worker_handshake(buffer);
        responder_ok(fd_cliente);


        t_buffer* buffer2 = contexto_dispatch(2, "AGING_1", 0);
        log_info(logger,"Enviando proceso 1");
        crear_y_enviar_paquete(fd_cliente, DISPATCH, buffer2, logger);
        usleep(3000 * 1000);
        log_info(logger,"Desalojando proceso 1");
        enviar_opcode(fd_cliente,DESALOJO);

        usleep(2000 * 1000);

        t_buffer* buffer3 = contexto_dispatch(5, "AGING_2", 0);
        log_info(logger,"Enviando proceso 2");
        crear_y_enviar_paquete(fd_cliente, DISPATCH, buffer3, logger);
        usleep(3000 * 1000);
        log_info(logger,"Desalojando proceso 2");
        enviar_opcode(fd_cliente,DESALOJO);
        
        */
       
        int fd_cliente = obtener_fd_cliente(fd);
        pthread_t cliente;
        if (pthread_create(&cliente, NULL, hilo_cliente, (void*)(intptr_t)fd_cliente) != 0){
            detener_ejecucion("Fallo la creacion del hilo de escuchas hilo_escucha()");
        }
        pthread_detach(cliente);
        
    }
    return NULL;
}