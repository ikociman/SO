#include "variables_globales.h"

int PID = -1;

t_list* cola[3];
t_list* workers;

pthread_mutex_t mutex_pid;
pthread_mutex_t mutex_workers;
pthread_mutex_t desalojo;
pthread_mutex_t desalojo_rta;
pthread_mutex_t mutex_cola[3];
sem_t planificar;