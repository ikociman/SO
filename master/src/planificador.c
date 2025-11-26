#include "planificador.h"

void* planificame_esta(void* arg){
    while(true){
        sem_wait(&planificar);
        if (strcmp(config->planificador, "FIFO") == 0) {
            t_worker* worker = asignar_worker_fifo();
            if(worker == NULL && config->show_errors){
                log_error(logger, "## No hay querys listas o workers libres");
            }
        } else {
            // El planificador NO es "FIFO"
            printf("El algoritmo NO es FIFO\n");
        }
    }
    return NULL;
}

/*
void replanificar(){
    if (strcmp(config->planificador, "FIFO") == 0) {
        t_worker* worker = asignar_worker_fifo();
        if(worker == NULL && config->show_errors){
            log_error(logger, "## No hay querys listas o workers libres");
        }
    } else {
        // El planificador NO es "FIFO"
        printf("El algoritmo NO es FIFO\n");
    }

    
}
*/
