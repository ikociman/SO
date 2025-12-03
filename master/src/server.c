#include "server.h"

void* hilo_escucha(void* arg){
    int fd = (int)(intptr_t)arg;
    bool so_sucks = true;
    while(so_sucks){
        
        int fd_cliente = obtener_fd_cliente(fd);
        //pthread_t cliente;
        t_opcode opcode = recibir_opcode(fd_cliente);
        t_buffer* buffer = recibir_buffer(fd_cliente, logger, config->show_errors);
        deserializar_worker_handshake(buffer);
        responder_ok(fd_cliente);


        t_buffer* buffer2 = contexto_dispatch(0, "AGING_1", 0);
        crear_y_enviar_paquete(fd_cliente, DISPATCH, buffer2, logger);
        usleep(3000 * 1000);
        printf("ENVIANDO DESALOJO 1: %d\n",opcode);
        enviar_opcode(fd_cliente,DESALOJO);

        usleep(2000 * 1000);

        t_buffer* buffer3 = contexto_dispatch(1, "AGING_2", 0);
        crear_y_enviar_paquete(fd_cliente, DISPATCH, buffer3, logger);
        usleep(3000 * 1000);
        printf("ENVIANDO DESALOJO 2: %d\n",opcode);
        enviar_opcode(fd_cliente,DESALOJO);
        
        /*
        int fd_cliente = obtener_fd_cliente(fd);
        pthread_t cliente;
        if (pthread_create(&cliente, NULL, hilo_cliente, (void*)(intptr_t)fd_cliente) != 0){
            detener_ejecucion("Fallo la creacion del hilo de escuchas hilo_escucha()");
        }
        */
        
    }
    return NULL;
}