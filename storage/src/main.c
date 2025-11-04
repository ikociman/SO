#include <includes.h>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s [archivo_config]\n", argv[0]);
        fprintf(stderr, "Ejemplo: ./bin/storage storage.config\n");
        return EXIT_FAILURE;
    }
    
    char* path_config = argv[1];
    
    inicializar_configs(path_config);
    inicializar_filesystem();
    
    log_debug(logger, "Configuración y filesystem inicializados");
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
