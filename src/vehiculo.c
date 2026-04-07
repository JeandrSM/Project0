#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "vehiculo.h"
#include "cola.h"

extern Cola cola_oeste;
extern Cola cola_este;

void agregar_vehiculo_al_mapa(int id, TipoVehiculo tipo);
void quitar_vehiculo_del_mapa(int id);

void* rutina_vehiculo(void* arg)
{
    Vehiculo* v = (Vehiculo*)arg;

    printf("Vehicle %d arrives (%s), [%s] (speed: %.2f)\n",
            v->id,
            v->tipo == AMBULANCIA ? "AMBULANCE" : "NORMAL",
            v->sentido == OESTE_ESTE ? "WEST>>>EAST" : "WEST<<<EAST",
            v->velocidad);

     agregar_vehiculo_al_mapa(v->id, v->tipo);

    if(v->sentido == OESTE_ESTE)
        cola_push(&cola_oeste,v->id,v->tipo,v->sentido);
    else
        cola_push(&cola_este,v->id,v->tipo,v->sentido);
    
    pthread_mutex_lock(&v->puente->mutex_puente);
    pthread_cond_broadcast(&v->puente->cond_puente);
    pthread_mutex_unlock(&v->puente->mutex_puente);    
    
    puente_entrar(v->puente,v->id,v->sentido, v->tipo);
/*
    if(v->sentido == OESTE_ESTE)
    {
        Nodo* n = cola_pop(&cola_oeste);
        if(n) free(n);
    }
    else
    {
        Nodo* n = cola_pop(&cola_este);
        if(n) free(n);
    }*/

    printf("Vehicle %d enters bridge (%s), [%s] (speed: %.2f)\n",
            v->id,
            v->tipo == AMBULANCIA ? "AMBULANCE" : "NORMAL",
            v->sentido == OESTE_ESTE ? "WEST>>>EAST" : "WEST<<<EAST",
            v->velocidad);

    puente_mover(v->puente,v->id,v->sentido,v->velocidad);

    puente_salir(v->puente);

    quitar_vehiculo_del_mapa(v->id);

    printf("Vehicle %d exits bridge\n",v->id);

    free(v);

    return NULL;
}