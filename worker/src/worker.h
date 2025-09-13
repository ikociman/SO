
#ifndef WORKER_H
#define WORKER_H

#include "includes.h"
#include <utils/utiles.h>
#include "config.h"

void inicializar_worker();
bool conectar_a_storage();
bool conectar_a_master();
void procesar_queries_del_master();
extern char* worker_id; 
extern int fd_master;
<<<<<<< HEAD
t_paquete* crear_paquete_vacio();

=======
extern int fd_storage;
>>>>>>> 0a60395 (WORKER: fixes y recepcion de tam de pagina)

#endif // SERVER_H
