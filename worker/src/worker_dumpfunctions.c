// #include <utils/utiles.h>
// #include <netdb.h>
// #include <sys/socket.h>
// #include <config.h>
// #include <worker.h>
// #include <includes.h>
// #include "worker_memoria.h"

// // Variables globales
// t_log* logger = NULL;
// t_worker_config* config = NULL;
// char* worker_id = NULL;
// int fd_master = -1;
// int fd_storage = -1;
// int tam_bloque = 0;
// bool worker_activo = true;

// void inicializar_worker(int argc, char* argv[]);
// void finalizar_worker(void);

// int main(int argc, char* argv[]) {
//     inicializar_worker(argc, argv);
    
//     // Primero conectar a Storage para obtener tamaÃ±o de bloque
//     if (!conectar_a_storage()) {
//         log_error(logger, "No se pudo conectar a Storage");
//         finalizar_worker();
//         exit(EXIT_FAILURE);
//     }
    
//     // Inicializar memoria después de obtener tamaño de bloque
//     if (!inicializar_memoria()) {
//         log_error(logger, "No se pudo inicializar la memoria");
//         finalizar_worker();
//         exit(EXIT_FAILURE);
//     }
    
//     //Conectar a Master
//     if (!conectar_a_master()) {
//         log_error(logger, "No se pudo conectar a Master");
//         finalizar_worker();
//         exit(EXIT_FAILURE);
//     }
    
//     log_info(logger, "Worker %s iniciado correctamente", worker_id);
    
//     // Atender peticiones del Master
//     atender_master();
    
//     finalizar_worker();
//     return 0;
// }

// void inicializar_worker(int argc, char* argv[]) {
//     if (argc != 3) {
//         printf("Uso: %s <archivo_config> <ID_Worker>\n", argv[0]);
//         exit(EXIT_FAILURE);
//     }
    
//     config = cargar_configuracion(argv[1]);
//     if (!config) {
//         printf("Error cargando configuraciÃ³n desde: %s\n", argv[1]);
//         exit(EXIT_FAILURE);
//     }
    
//     worker_id = string_duplicate(argv[2]);
    
//     logger = log_create("worker.log", "Worker", true, log_level_from_string(config->log_level));
//     if (!logger) {
//         printf("Error creando logger\n");
//         exit(EXIT_FAILURE);
//     }
    
//     log_info(logger, "=== Iniciando Worker ID: %s ===", worker_id);
//     log_info(logger, "Configuración cargada desde: %s", argv[1]);
//     log_info(logger, "TamaÃ±o memoria configurado: %d bytes", config->tam_memoria);
//     log_info(logger, "Algoritmo reemplazo: %s", config->algoritmo_reemplazo);
//     log_info(logger, "Path de queries: %s", config->path_queries);
// }

// void finalizar_worker(void) {
//     log_info(logger, "=== Finalizando Worker %s ===", worker_id ? worker_id : "UNKNOWN");
    
//     // Desconectar de ambos mÃ³dulos
//     desconectar_de_master();
//     desconectar_de_storage();
    
//     // Destruir memoria
//     destruir_memoria();
    
//     // Liberar config
//     if (config) {
//         destruir_configuracion(config);
//         config = NULL;
//     }
    
//     if (worker_id) {
//         free(worker_id);
//         worker_id = NULL;
//     }
    
//     if (logger) {
//         log_info(logger, "Worker finalizado correctamente");
//         log_destroy(logger);
//         logger = NULL;
//     }
// }