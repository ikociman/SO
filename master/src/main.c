#include "includes.h"

int main(int argc, char* argv[]) {
    
    if (argc != 2) {
        detener_ejecucion("Debes agregar archivo de configuracion, por defecto : ./bin/master master.config");
    }

    inicializar_configs(argv[1]);
    inicializaciones();

    int fd = iniciar_servidor(config->puerto);
    pthread_t hilo_servidor, hilo_planificador; //,hilo_aging;
    /*
    if(strcmp(config->planificador, "PRIORIDADES") == 0 && config->tiempo_aging!=0){
        if (pthread_create(&hilo_aging, NULL, aplicar_aging, NULL) != 0){
            detener_ejecucion("Fallo la creacion del hilo de aging");
        }
    }
    */
    if (pthread_create(&hilo_planificador, NULL, planificame_esta, NULL) != 0){
    	detener_ejecucion("Fallo la creacion del hilo de planificacion");
    }
    if (pthread_create(&hilo_servidor, NULL, hilo_escucha, (void*)(intptr_t)fd) != 0){
    	detener_ejecucion("Fallo la creacion del hilo de escuchas iniciar_servidor_master()");
    }

    // Lo que liberamos una vez ejecute todo
    // Limpieza de memoria y cierre de conexiones, evitemos leaks entre todos
    //  PD: lenguajes mas modernos y no esta momia tienen garbage collector!
    //pthread_join(hilo_aging, NULL);
    pthread_join(hilo_servidor, NULL);
    pthread_join(hilo_planificador, NULL);
    cerrar_servidor(fd);
    free_configs();
    return 0;
}