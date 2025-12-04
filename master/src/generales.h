#ifndef GENERALES_H
#define GENERALES_H

#include "includes.h"

void inicializar_colas();
void inicializaciones();
t_pcb* nuevo_pcb(t_query_handshake* query_control, int QID, int socket_query);
t_worker* nuevo_worker(t_worker_handshake* worker, int socket_worker);
int agregar_worker(t_worker *worker);
int cantidad_de_workers();
bool tiene_pid_menos_uno(void* elemento);
t_list* workers_libres();
t_worker* asignar_worker_fifo();
int remover_worker(t_worker *worker);
t_pcb* mover_entre_colas(t_estados from, t_estados to, int pid);
t_pcb* obtener_pcb_y_remover(t_estados estado_de_cola, int query_id_buscado);
t_pcb* buscar_pcb_por_pid(t_estados estado, int query_id_buscado);
void print_colas(t_pcb* pcb);
bool desalojar_proceso(t_pcb* pcb, bool query_control_desconectado);
void liberar_lectura(t_read* r);
void liberar_worker(t_worker* worker);
void free_t_handshake(t_query_handshake* query_control);
void free_t_worker_handshake(t_worker_handshake* worker);
void free_pcb(t_pcb* pcb);

#endif
