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
            //printf("El algoritmo NO es FIFO\n");
            pthread_mutex_lock(&mutex_workers);   
            t_worker* worker = NULL; 
            t_list* workers_sin_pid = list_filter(workers, tiene_pid_menos_uno);
            if(list_size(workers)>0){
                if(list_size(workers_sin_pid)>0){
                    // No hace falta desalojar
                    t_pcb* query_pcb = seleccionar_proceso_mayor_prioridad();
                    if(query_pcb!=NULL){
                        worker = list_get(workers_sin_pid, 0);
                        query_pcb->worker_fd = worker->fd;
                        worker->pid_asociado = query_pcb->query_id; 
                        worker->pcb = query_pcb;
                        query_pcb->worker = worker;
                        query_pcb->estado = ESTADO_EXEC;
                        cola_add(ESTADO_EXEC, query_pcb);
                        sem_post(&(worker->asignado));
                        print_colas(query_pcb);
                    }
                }else{
                    // Ver si desalojo
                    pthread_mutex_lock(&mutex_cola[ESTADO_READY]);  
                    pthread_mutex_lock(&mutex_cola[ESTADO_EXEC]);  
                    t_pcb* ready = (t_pcb*)list_get_minimum(cola[ESTADO_READY], comparar_prioridad);
                    t_pcb* exec = (t_pcb*)list_get_minimum(cola[ESTADO_EXEC], comparar_prioridad);
                    if(ready->prioridad < exec->prioridad){
                        // Desalojar                        
                        desalojar_proceso(exec, false);
                        pthread_mutex_lock(&desalojo);
                        pthread_mutex_unlock(&mutex_cola[ESTADO_EXEC]);  
                        pthread_mutex_unlock(&mutex_cola[ESTADO_READY]); 
                        t_worker* exec_worker = exec->worker;
                        exec->worker = NULL;
                        ready->worker = exec_worker;
                        exec_worker->pcb = ready;
                        exec_worker->pid_asociado = ready->query_id;
                        mover_entre_colas(ESTADO_EXEC, ESTADO_READY, exec->query_id);
                        mover_entre_colas(ESTADO_READY, ESTADO_EXEC, ready->query_id);
                        sem_post(&(exec_worker->asignado));
                    }else{
                        pthread_mutex_unlock(&mutex_cola[ESTADO_EXEC]);  
                        pthread_mutex_unlock(&mutex_cola[ESTADO_READY]); 
                    }                    
                }
            }else{
                log_error(logger, "## No hay workers para asociar a la query");
            }
            pthread_mutex_unlock(&mutex_workers);
        }
    }
    return NULL;
}

void* aplicar_aging(void* arg){
    while(true) {
        usleep(config->tiempo_aging * 1000); // Convertir a microsegundos
        printf("Aplicando Aging\n\n\n");
    }
}

void* comparar_prioridad(void* pcb1, void* pcb2) {
    t_pcb* p1 = (t_pcb*)pcb1;
    t_pcb* p2 = (t_pcb*)pcb2;
    return (p1->prioridad <= p2->prioridad) ? pcb1 : pcb2;
}

t_pcb* seleccionar_proceso_mayor_prioridad(){
    pthread_mutex_lock(&mutex_cola[ESTADO_READY]);    
    if(list_size(cola[ESTADO_READY]) > 0){
        t_pcb* proceso = (t_pcb*)list_get_minimum(cola[ESTADO_READY], comparar_prioridad);
        list_remove_element(cola[ESTADO_READY], proceso);
        pthread_mutex_unlock(&mutex_cola[ESTADO_READY]);
        return proceso;
    }    
    pthread_mutex_unlock(&mutex_cola[ESTADO_READY]);
    return NULL; // Importante: retornar NULL si la lista está vacía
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
