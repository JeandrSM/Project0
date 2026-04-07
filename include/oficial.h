#ifndef OFICIAL_H
#define OFICIAL_H

#include "puente.h"

/*
 * Hilo controlador del sentido OESTE -> ESTE (turno 0).
 * Gestiona el paso de vehículos, el límite Ki y la prioridad
 * de ambulancias provenientes del lado ESTE.
 */
void* controlador_oficial_oeste(void* arg);

/*
 * Hilo controlador del sentido ESTE -> OESTE (turno 1).
 * Gestiona el paso de vehículos, el límite Ki y la prioridad
 * de ambulancias provenientes del lado OESTE.
 */
void* controlador_oficial_este(void* arg);

#endif