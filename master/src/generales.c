#include "generales.h"

void inicializaciones(){
    inicializar_colas();
    sem_init(&planificar, 0, 0);
    workers = list_create();
}

void inicializar_colas(){
    for (t_estados estado = ESTADO_READY; estado <= ESTADO_EXIT; estado++) {
        cola[estado] = list_create();
        pthread_mutex_init(&mutex_cola[estado], NULL);
    }
    pthread_mutex_init(&mutex_workers, NULL);
    pthread_mutex_init(&desalojo, NULL);
    pthread_mutex_init(&desalojo_rta, NULL);
    pthread_mutex_init(&mutex_pid, NULL);
    pthread_mutex_lock(&desalojo);
    pthread_mutex_lock(&desalojo_rta);
}

void liberar_lectura(t_read* r) {
    if (r == NULL) return;
    free(r->file_name);
    free(r->tag_name);
    free(r->contenido);
    free(r);
}

void free_t_handshake(t_query_handshake* query_control){
    free(query_control->path_query);
    free(query_control);
}

void free_t_worker_handshake(t_worker_handshake* worker){
    free(worker->id);
    free(worker);
}

t_pcb* nuevo_pcb(t_query_handshake* query_control, int QID, int socket_query){
    t_pcb* pcb = malloc(sizeof(t_pcb));
    t_temporal* temp = temporal_create();
    pcb->timestamp_ingreso_ready = temporal_gettime(temp);
    temporal_destroy(temp);
    pcb->query_id = QID;
    pcb->prioridad = query_control->prioridad;
    pcb->prioridad_original = query_control->prioridad;
    pcb->program_counter = 0;
    pcb->path_query = strdup(query_control->path_query);
    pcb->estado = ESTADO_READY;
    pcb->socket_query_control = socket_query;
    pcb->worker_fd = -1;
    pcb->query_control_desconectada = false;
    pcb->solicitud_desalojo = false;
    pcb->query_finalizada = false;
    pcb->worker = NULL;
    if(strcmp(config->planificador, "PRIORIDADES") == 0 && config->tiempo_aging!=0 && pcb->prioridad>0){
        pthread_t hilo_aging;
        pthread_create(&hilo_aging, NULL, hilo_aging_query, pcb);
        pthread_detach(hilo_aging);
    }
    return pcb;
}

t_worker* nuevo_worker(t_worker_handshake* worker, int socket_worker){
    t_worker* workerScope = malloc(sizeof(t_worker));
    workerScope->id = strdup(worker->id);
    workerScope->fd = socket_worker;
    sem_init(&(workerScope->asignado), 0, 0);
    workerScope->pid_asociado = -1;
    workerScope->pcb = NULL;
    return workerScope;
}

int agregar_worker(t_worker *worker){
    pthread_mutex_lock(&mutex_workers);
    list_add(workers, worker);
    int cantidad = list_size(workers);
    pthread_mutex_unlock(&mutex_workers);
    return cantidad;
}

int remover_worker(t_worker *worker){
    pthread_mutex_lock(&mutex_workers);
    list_remove_element(workers, worker);
    int cantidad = list_size(workers);
    pthread_mutex_unlock(&mutex_workers);    
    // Liberar memoria del worker
    free(worker->id);
    sem_destroy(&(worker->asignado));
    free(worker);    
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

t_pcb* obtener_pcb_y_remover(t_estados estado_de_cola, int query_id_buscado){
    pthread_mutex_lock(&mutex_cola[estado_de_cola]);
    for (int i = 0; i < list_size(cola[estado_de_cola]); i++) {
        t_pcb* pcb = (t_pcb*)list_get(cola[estado_de_cola], i);
        if (pcb->query_id == query_id_buscado) {
            list_remove(cola[estado_de_cola], i);
            pthread_mutex_unlock(&mutex_cola[estado_de_cola]);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_cola[estado_de_cola]);
    return NULL;
}

bool desalojar_proceso(t_pcb* pcb, bool query_control_desconectado){
    int32_t opcode = DESALOJO;
    if(query_control_desconectado){
        pcb->query_control_desconectada = true;
    }else{
        pcb->solicitud_desalojo = true;
    }    
    if(send(pcb->worker_fd, &opcode, sizeof(int32_t), 0)){
        return true;
    }else{
        return false;
    }
}

void free_pcb(t_pcb* pcb){
    if(pcb == NULL) return;
    if(pcb->path_query != NULL){
        free(pcb->path_query);
    }
    if(pcb->worker != NULL){
        pcb->worker->pid_asociado = -1;
        pcb->worker->pcb = NULL;
        pcb->worker = NULL;
    }
    free(pcb);
}

t_pcb* mover_entre_colas(t_estados from, t_estados to, int pid){
    t_pcb* pcb = obtener_pcb_y_remover(from, pid);
    if(pcb==NULL){
        return NULL;
    }
    if(to==ESTADO_EXIT){
        pcb->worker = NULL;
        
    }
    if(to==ESTADO_READY && from==ESTADO_EXEC){
        t_temporal* temp = temporal_create();
        pcb->timestamp_ingreso_ready = temporal_gettime(temp);
        temporal_destroy(temp);
    }
    pcb->estado = to;
    cola_add(to, pcb);
    print_colas(pcb);
    if(to==ESTADO_READY){
        if(strcmp(config->planificador, "PRIORIDADES") == 0 && config->tiempo_aging!=0 && pcb->prioridad>0){
            pthread_t hilo_aging;
            pthread_create(&hilo_aging, NULL, hilo_aging_query, pcb);
            pthread_detach(hilo_aging);
        }
    }
    return pcb;
}

void print_colas(t_pcb* pcb){
    if(pcb==NULL){
        printf("\n====================================\n-> COLA READY : %d\n-  COLA EXEC : %d\n-  COLA EXIT : %d \n====================================\n", list_size(cola[ESTADO_READY]), list_size(cola[ESTADO_EXEC]), list_size(cola[ESTADO_EXIT]));
    }else{
        if(config->show_errors){
            switch (pcb->estado) {
            case ESTADO_READY:
                printf("\n============= QID : %d ==============\n-> COLA READY : %d\n-  COLA EXEC : %d\n-  COLA EXIT : %d \n====================================\n",pcb->query_id, list_size(cola[ESTADO_READY]), list_size(cola[ESTADO_EXEC]), list_size(cola[ESTADO_EXIT]));
                break;
            case ESTADO_EXEC:
                printf("\n============= QID : %d ==============\n-  COLA READY : %d\n-> COLA EXEC : %d\n-  COLA EXIT : %d \n====================================\n",pcb->query_id, list_size(cola[ESTADO_READY]), list_size(cola[ESTADO_EXEC]), list_size(cola[ESTADO_EXIT]));
                break;
            default:
                printf("\n============= QID : %d ==============\n-  COLA READY : %d\n-  COLA EXEC : %d\n-> COLA EXIT : %d \n====================================\n",pcb->query_id, list_size(cola[ESTADO_READY]), list_size(cola[ESTADO_EXEC]), list_size(cola[ESTADO_EXIT]));
            }
        }
    }
}

void liberar_worker(t_worker* worker){
    sem_post(&(worker->asignado)); 
    worker->pid_asociado = -1;
    worker->pcb = NULL;
    sem_post(&planificar); 
}

t_worker* asignar_worker_fifo(){
    // Inicializa el puntero de worker en NULL
    t_worker* worker = NULL;
    // Adquiere el lock de la cola READY para acceso exclusivo
    pthread_mutex_lock(&mutex_cola[ESTADO_READY]);    
    // Verifica si hay queries en estado READY
    if(list_size(cola[ESTADO_READY]) > 0){
        // Adquiere el lock de la lista de workers
        pthread_mutex_lock(&mutex_workers);
        // Obtiene lista de workers libres (con pid_asociado == -1)
        t_list* workers_sin_pid = list_filter(workers, tiene_pid_menos_uno);
        // Verifica si hay workers disponibles
        if(list_size(workers_sin_pid)>0){
            // Obtiene el primer worker libre de la lista filtrada
            worker = list_get(workers_sin_pid, 0);
            // Extrae la primera query de la cola READY (FIFO)
            t_pcb* query_pcb = list_remove(cola[ESTADO_READY], 0);
            // Libera el lock de READY ya que terminó de usar esa cola
            pthread_mutex_unlock(&mutex_cola[ESTADO_READY]);
            // Asigna el file descriptor del worker a la query
            query_pcb->worker_fd = worker->fd;
            // Asocia el worker con el ID de la query
            worker->pid_asociado = query_pcb->query_id;  
            worker->pcb = query_pcb;
            query_pcb->worker = worker;
            query_pcb->estado = ESTADO_EXEC;        
            // Añade la query a la cola EXEC (ejecución)
            cola_add(ESTADO_EXEC, query_pcb);
            // Señaliza al worker que tiene una query asignada (sem_post despierta el worker)            
            sem_post(&(worker->asignado));
            print_colas(query_pcb);
        }else{
            // Si no hay workers disponibles, libera el lock de READY
            pthread_mutex_unlock(&mutex_cola[ESTADO_READY]);
        }
        // Libera el lock de workers
        pthread_mutex_unlock(&mutex_workers);
    }else{
        // Si no hay queries en READY, libera el lock inmediatamente
        pthread_mutex_unlock(&mutex_cola[ESTADO_READY]);
    }
    // Retorna el worker asignado (NULL si no se pudo asignar)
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

