#include "colas.h"


void agregar_a_ready(t_pcb* pcb){
    cola_add(READY, pcb);
    replanificar();
}