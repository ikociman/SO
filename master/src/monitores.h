#ifndef MONITORES_H
#define MONITORES_H

#include "includes.h"

int incrementar_pid();
void cola_add(t_estados estado, t_pcb* pcb);
int incrementar_workers();
int decrementar_workers();
int querys_en_cola(t_estados estado);

#endif
