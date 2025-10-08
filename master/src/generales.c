#include "generales.h"

void inicializaciones(){
    inicializar_colas();
    workers = list_create();
}

void inicializar_colas(){
    for (t_estados estado = READY; estado <= EXIT; estado++) {
        cola[estado] = list_create();
        pthread_mutex_init(&mutex_cola[estado], NULL);
    }
}

t_pcb* nuevo_pcb(t_query_handshake* query_control, int QID, int socket_query){
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->query_id = QID;
    pcb->prioridad = query_control->prioridad;
    pcb->prioridad_original = query_control->prioridad;
    pcb->program_counter = 0;
    pcb->path_query = strdup(query_control->path_query);
    pcb->estado = READY;
    pcb->socket_query_control = socket_query;
    pcb->worker_fd = -1;
    pcb->tiempo_ingreso_ready = 0;
    pcb->tiempo_ultima_actualizacion_aging = 0;
    pcb->tiempo_creacion = 0;
    pcb->fue_desalojada = false;
    return pcb;
}

t_worker* nuevo_worker(t_worker_handshake* worker, int socket_worker){
    t_worker* workerScope = malloc(sizeof(t_worker));
    workerScope->id = strdup(worker->id);
    workerScope->fd = socket_worker;
    sem_init(&(workerScope->asignado), 0, 0);
    workerScope->pid_asociado = -1;
    return workerScope;
}

int agregar_worker(t_worker *worker){
    pthread_mutex_lock(&mutex_workers);
    list_add(workers, worker);
    int cantidad = list_size(workers);
    pthread_mutex_unlock(&mutex_workers);
    return cantidad;
}

int cantidad_de_workers(){
    pthread_mutex_lock(&mutex_workers);
    int cantidad = list_size(workers);
    pthread_mutex_unlock(&mutex_workers);
    return cantidad;
}

bool tiene_pid_menos_uno(void* elemento) {
    t_worker* worker = (t_worker*) elemento;
    return worker->pid_asociado == -1;
}

t_list* workers_libres(){
    pthread_mutex_lock(&mutex_workers);
    t_list* workers_sin_pid = list_filter(workers, tiene_pid_menos_uno);
    pthread_mutex_unlock(&mutex_workers);
    return workers_sin_pid;
}

t_worker* asignar_worker_fifo(){
    t_worker* worker = NULL;
    pthread_mutex_lock(&mutex_cola[READY]);
    if(list_size(cola[READY]) > 0){
        pthread_mutex_lock(&mutex_workers);
        t_list* workers_sin_pid = list_filter(workers, tiene_pid_menos_uno);
        if(list_size(workers_sin_pid)>0){
            worker = list_get(workers_sin_pid, 0);
            t_pcb* query_pcb = list_remove(cola[READY], 0);
            pthread_mutex_unlock(&mutex_cola[READY]);
            query_pcb->worker_fd = worker->fd;
            worker->pid_asociado = query_pcb->query_id;
            pthread_mutex_lock(&mutex_cola[EXEC]);
            cola_add(EXEC, query_pcb);
            pthread_mutex_unlock(&mutex_cola[EXEC]);    
            sem_post(&(worker->asignado));    
        }else{
            pthread_mutex_unlock(&mutex_cola[READY]);
        }
        pthread_mutex_unlock(&mutex_workers);
    }else{
        pthread_mutex_unlock(&mutex_cola[READY]);
    }
    return worker;
}


t_pcb* buscar_pcb_por_pid(t_estados estado_de_cola, int query_id_buscado){
    pthread_mutex_lock(&mutex_cola[estado_de_cola]);
    for (int i = 0; i < list_size(cola[estado_de_cola]); i++) {
        t_pcb* pcb = (t_pcb*)list_get(cola[estado_de_cola], i);
        if (pcb->query_id == query_id_buscado) {
            pthread_mutex_unlock(&mutex_cola[estado_de_cola]);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_cola[estado_de_cola]);
    return NULL;
}