#ifndef PUENTE_H
#define PUENTE_H

#include <pthread.h>
#include "config.h"

typedef struct {

    int longitud;

    int* posiciones;
    pthread_mutex_t* mutex_pos;
    pthread_cond_t* cond_pos;

    Sentido sentido_actual;
    int vehiculos_en_puente;

    pthread_mutex_t mutex_puente;
    pthread_cond_t cond_puente;

    ModoOperacion modo;

    // Variables para modo SEMÁFORO (2 hilos)
    pthread_t hilo_semaforo_oeste;
    pthread_t hilo_semaforo_este;
    int tiempo_verde_oeste;
    int tiempo_verde_este;
    int semaforo_activo;
    int semaforo_ejecutando;
    int turno_semaforo;        // 0 = OESTE, 1 = ESTE

    // Variables comunes para prioridad de ambulancias
    int ambulancia_esperando;  
    int id_ambulancia_prioritaria;
    Sentido sentido_ambulancia;

    // Variables para modo TRANSITO
    pthread_t h_oficial_oeste;
    pthread_t h_oficial_este;
    int turno; //EN 0 es oeste y en 1 es este
    int Ki_OESTE;
    int Ki_ESTE;
    int oficial_activo;
    int k_pasados;





} Puente;

void puente_init(Puente* p, int longitud, ModoOperacion modo, Configuracion* config);
void puente_destruir(Puente* p);

void puente_entrar(Puente* p, int id, Sentido dir, TipoVehiculo tipo );
void puente_salir(Puente* p);

void puente_mover(Puente* p, int id, Sentido dir, double velocidad);

void puente_imprimir(Puente* p);

#endif
