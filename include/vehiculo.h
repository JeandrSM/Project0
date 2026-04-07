#ifndef VEHICULO_H
#define VEHICULO_H

#include <pthread.h>
#include "config.h"
#include "puente.h"

typedef struct {

    int id;
    TipoVehiculo tipo;
    Sentido sentido;

    double velocidad;

    Puente* puente;

    pthread_t thread;

} Vehiculo;

void* rutina_vehiculo(void* arg);

#endif