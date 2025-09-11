#include <includes.h>



int main(int argc, char* argv[]) {
    inicializar_configs();
    log_debug(logger, "inicie configs");
    int fd = iniciar_servidor(config->puerto);
    log_debug(logger, "inicie server");
    pthread_t hilo_servidor;
    log_debug(logger, "hilo escucha1");

    if (pthread_create(&hilo_servidor, NULL, hilo_escucha, (void*)(intptr_t)fd) != 0){
    	detener_ejecucion("Fallo la creacion del hilo de escuchas iniciar_servidor_master()");
    }
    pthread_join(hilo_servidor, NULL);
    cerrar_servidor(fd);
    free_configs();
    return 0;
}
