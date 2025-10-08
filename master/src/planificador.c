#include "planificador.h"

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

