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
    STORAGE = 8
} t_opcode;

#endif // OPCODE_H
