#include "colas.h"


void agregar_a_ready(t_pcb* pcb){
    cola_add(ESTADO_READY, pcb);
    print_colas(pcb);
    replanificar();
}