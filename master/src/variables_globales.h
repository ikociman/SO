#ifndef VARIABLES_GLOBALES_H
#define VARIABLES_GLOBALES_H
#include "includes.h"

// Generales
extern int PID;

// Colas
extern t_list* cola[3];
extern t_list* workers;

// Mutex
extern pthread_mutex_t mutex_pid;
extern pthread_mutex_t mutex_workers;
extern pthread_mutex_t desalojo;
extern pthread_mutex_t desalojo_rta;
extern pthread_mutex_t mutex_cola[3];
extern sem_t planificar;

#endif
