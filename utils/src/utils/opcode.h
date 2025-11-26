#ifndef OPCODE_H
#define OPCODE_H

typedef enum{
    HANDSHAKE = 1,
    OK = 2,
    ERROR = 3,
    WORKER = 4,
    QUERY_CONTROL = 5,
    TAM_BLOQUE = 6,
    MASTER = 7,
    STORAGE = 8,
    CREAR_FILE = 9,
    TRUNCAR_FILE = 10,
    TAG_FILE = 11,
    COMMIT_TAG = 12,
    ESCRITURA_BLOQUE = 13,
    LECTURA_BLOQUE = 14,
    ELIMINAR_TAG = 15,
    DISPATCH = 16, 
    RESPUESTA_LECTURA = 17,
    DESALOJO = 18
} t_opcode;

#endif // OPCODE_H
