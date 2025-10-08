#include "monitores.h"

int incrementar_pid(){
    pthread_mutex_lock(&mutex_pid);
    ++PID;
    int id = PID;
    pthread_mutex_unlock(&mutex_pid);
    return id;
}

void cola_add(t_estados estado, t_pcb* pcb){
    pthread_mutex_lock(&mutex_cola[estado]);
    list_add(cola[estado], pcb);
    pthread_mutex_unlock(&mutex_cola[estado]);
}

int querys_en_cola(t_estados estado){
    pthread_mutex_lock(&mutex_cola[estado]);
    int size = list_size(cola[estado]);
    pthread_mutex_unlock(&mutex_cola[estado]);
    return size;
}