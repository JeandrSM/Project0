#ifndef COLA_H
#define COLA_H

#include <pthread.h>
#include "config.h"

typedef struct Nodo {
    int id;
    TipoVehiculo tipo;
    Sentido sentido;
    struct Nodo* siguiente;
} Nodo;

typedef struct {
    Nodo* frente;
    Nodo* final;
    int tamano;
    pthread_mutex_t mutex;
} Cola;

void cola_init(Cola* c);
void cola_push(Cola* c, int id, TipoVehiculo tipo, Sentido sentido);
Nodo* cola_pop(Cola* c);
Nodo* cola_frente(Cola* c);
void cola_imprimir(Cola* c);
int cola_vacia(Cola* c);

#endif