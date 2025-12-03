#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H
#include "includes.h"

void* planificame_esta(void* arg);
void* aplicar_aging(void* arg);
t_pcb* seleccionar_proceso_mayor_prioridad();
void* comparar_prioridad(void* pcb1, void* pcb2);
void* aplicar_aging(void* arg);
void* hilo_aging_query(void* arg);
void planificar_con_desalojo();

#endif
