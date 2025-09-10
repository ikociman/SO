#include "server.h"

void* hilo_escucha(void* arg){
    int fd = (int)(intptr_t)arg;
    bool so_sucks = true;
    while(so_sucks){
        int fd_cliente = obtener_fd_cliente(fd);
        pthread_t cliente;
        if (pthread_create(&cliente, NULL, hilo_cliente, (void*)(intptr_t)fd_cliente) != 0){
            detener_ejecucion("Fallo la creacion del hilo de escuchas hilo_escucha()");
        }
    }
    return NULL;
}
