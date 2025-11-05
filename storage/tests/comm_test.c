#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../utils/src/utils/comunicacion.h"
#include "../../utils/src/utils/opcode.h"

// Cliente de prueba simple para Storage
// Pasos:
// 1) conectar
// 2) handshake (WORKER)
// 3) recibir OK y TAM_BLOQUE
// 4) enviar CREAR_FILE (query_id=1, nombre_file="testfile", tag="v1")
// 5) enviar ESCRITURA_BLOQUE (escribir "hola mundo")
// 6) enviar LECTURA_BLOQUE (leer y mostrar)

int main(int argc, char** argv){
    if(argc < 3){
        fprintf(stderr, "Uso: %s <ip> <puerto>\n", argv[0]);
        return 1;
    }
    char* ip = argv[1];
    int puerto = atoi(argv[2]);

    int fd = conectar_a_servidor(ip, puerto);
    printf("Conectado fd=%d\n", fd);

    // Handshake: enviar id worker
    
    uint32_t length = strlen("worker1")+1;
    uint32_t buffer_size = sizeof(uint32_t) + length;
    t_buffer* bhs = buffer_create(buffer_size);
    buffer_add_string(bhs, length, "worker1");
    handshake(fd, HANDSHAKE, bhs, NULL);
    printf("Handshake enviado y confirmado\n");

    // Recibir TAM_BLOQUE
    t_opcode op = recibir_opcode(fd);
    if(op != TAM_BLOQUE){
        printf("No vino TAM_BLOQUE, vino %d\n", op);
    } else {
        t_buffer* buf = recibir_buffer(fd, NULL, false);
        int bs = buffer_read_int(buf);
        printf("TAMANIO_BLOQUE recibido: %d\n", bs);
        buffer_destroy(buf);
    }

    // CREAR_FILE
    t_buffer* bcf = buffer_create(sizeof(int) + (4+strlen("testfile")) + (4+strlen("v1")));
    buffer_add_int(bcf, 1); // query_id
    buffer_add_string(bcf, strlen("testfile"), "testfile");
    buffer_add_string(bcf, strlen("v1"), "v1");
    crear_y_enviar_paquete(fd, CREAR_FILE, bcf, NULL);
    printf("CREAR_FILE enviado\n");
    // esperar OK
    op = recibir_opcode(fd);
    printf("Resp CREAR_FILE: %d\n", op);

    // ESCRITURA_BLOQUE
    char* contenido = "hola mundo";
    t_buffer* bew = buffer_create(sizeof(int) + (4+strlen("testfile")) + (4+strlen("v1")) + sizeof(int) + (4+strlen(contenido)));
    buffer_add_int(bew, 2); // query_id
    buffer_add_string(bew, strlen("testfile"), "testfile");
    buffer_add_string(bew, strlen("v1"), "v1");
    buffer_add_int(bew, 0); // base
    buffer_add_string(bew, strlen(contenido), contenido);
    crear_y_enviar_paquete(fd, ESCRITURA_BLOQUE, bew, NULL);
    printf("ESCRITURA_BLOQUE enviado\n");
    op = recibir_opcode(fd);
    printf("Resp ESCRITURA_BLOQUE: %d\n", op);

    // LECTURA_BLOQUE
    t_buffer* br = buffer_create(sizeof(int) + (4+strlen("testfile")) + (4+strlen("v1")) + sizeof(int) + sizeof(int));
    buffer_add_int(br, 3); // query_id
    buffer_add_string(br, strlen("testfile"), "testfile");
    buffer_add_string(br, strlen("v1"), "v1");
    buffer_add_int(br, 0); // base
    buffer_add_int(br, strlen(contenido)); // tamanio
    crear_y_enviar_paquete(fd, LECTURA_BLOQUE, br, NULL);
    printf("LECTURA_BLOQUE enviado\n");

    // esperar RESPUESTA_LECTURA
    op = recibir_opcode(fd);
    printf("Opcode respuesta lectura: %d\n", op);
    if(op == RESPUESTA_LECTURA){
        t_buffer* buf = recibir_buffer(fd, NULL, false);
        uint32_t len;
        char* msg = buffer_read_string(buf, &len);
        printf("Contenido leido: %s (len=%u)\n", msg, len-1);
        free(msg);
        buffer_destroy(buf);
    } else {
        printf("No llegó respuesta de lectura correcta\n");
    }

    close(fd);
    return 0;
}
