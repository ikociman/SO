#include "includes.h"

int main(int argc, char *argv[]){
    inicializar_configs(argc, argv);
    int fd_master = conectar_con_master(argv[2], atoi(argv[3]));
    escucha(fd_master);
    close(fd_master);
    free_configs();
}