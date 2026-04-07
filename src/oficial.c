#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "oficial.h"
#include "puente.h"
#include "cola.h"

extern Cola cola_oeste;
extern Cola cola_este;


static int cola_tiene_autos(Cola* c) {
    pthread_mutex_lock(&c->mutex);
    int tiene = (c->frente != NULL);
    pthread_mutex_unlock(&c->mutex);
    return tiene;
}

/*  CONTROLADOR OFICIAL — SENTIDO OESTE -> ESTE  (turno 0)            */
void* controlador_oficial_oeste(void* arg) {
    Puente* p = (Puente*)arg;

    while (p->oficial_activo) {
        pthread_mutex_lock(&p->mutex_puente);

        /* Esperar mi turno (turno 0 = oeste) */
        while (p->turno != 0 && p->oficial_activo)
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

        if (!p->oficial_activo) { pthread_mutex_unlock(&p->mutex_puente); break; }

        /* --- Inicio de turno OESTE --- */
        p->sentido_actual       = OESTE_ESTE;
        p->k_pasados            = 0;
        p->ambulancia_esperando = 0;

        printf("West Officer: active turn (Ki=%d)\n", p->Ki_OESTE);
        pthread_cond_broadcast(&p->cond_puente);

        /* Bucle de turno */
        while (1) {
            /* Condición 1: se alcanzó el límite K */
            if (p->k_pasados >= p->Ki_OESTE) {
                printf("West Officer: K=%d reached, yielding turn\n", p->Ki_OESTE);
                break;
            }

            /* Condición 2: cola oeste vacía pero hay autos al este */
            if (!cola_tiene_autos(&cola_oeste) &&
                p->vehiculos_en_puente == 0   &&
                cola_tiene_autos(&cola_este)) {
                printf("West Officer: empty queue and bridge with cars at east, yielding turn\n");
                break;
            }

            /* Condición 3: ambulancia del lado contrario */
            if (p->ambulancia_esperando && p->sentido_ambulancia == ESTE_OESTE) {
                int k_guardado = p->k_pasados;

                /* Fase 1: cerrar y drenar */
                p->sentido_actual = -1;
                pthread_cond_broadcast(&p->cond_puente);
                while (p->vehiculos_en_puente > 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

                /* Fase 2: abrir para la ambulancia */
                p->sentido_actual = ESTE_OESTE;
                pthread_cond_broadcast(&p->cond_puente);

                /* Esperar que la ambulancia entre */
                while (p->vehiculos_en_puente == 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

                /* Esperar que la ambulancia salga */
                while (p->vehiculos_en_puente > 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

                p->ambulancia_esperando      = 0;
                p->id_ambulancia_prioritaria = -1;

                /* Restaurar turno */
                p->sentido_actual = OESTE_ESTE;
                p->k_pasados      = k_guardado;
                printf("West Officer: resuming turn (k=%d/%d)\n", k_guardado, p->Ki_OESTE);
                pthread_cond_broadcast(&p->cond_puente);
                continue;
            }

            /* Detectar ambulancia al lado contrario */
            if (!p->ambulancia_esperando) {
                pthread_mutex_lock(&cola_oeste.mutex);
                Nodo* frente_propio = cola_frente(&cola_oeste);
                int mi_frente_es_ambulancia = (frente_propio && frente_propio->tipo == AMBULANCIA);
                pthread_mutex_unlock(&cola_oeste.mutex);

                if (!mi_frente_es_ambulancia) {
                    pthread_mutex_lock(&cola_este.mutex);
                    Nodo* frente_contrario = cola_frente(&cola_este);
                    if (frente_contrario && frente_contrario->tipo == AMBULANCIA) {
                        p->ambulancia_esperando      = 1;
                        p->id_ambulancia_prioritaria = frente_contrario->id;
                        p->sentido_ambulancia        = ESTE_OESTE;
                        printf("West Officer detects ambulance %d waiting at EAST\n",
                               frente_contrario->id);
                        pthread_cond_broadcast(&p->cond_puente);
                    }
                    pthread_mutex_unlock(&cola_este.mutex);
                }
            }

            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }

        /* Cerrar el puente y vaciar antes de ceder */
        p->sentido_actual = -1;
        pthread_cond_broadcast(&p->cond_puente);
        while (p->vehiculos_en_puente > 0)
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

        /* Atender ambulancia pendiente que quedó tras alcanzar K */
        if (p->ambulancia_esperando && p->sentido_ambulancia == ESTE_OESTE) {
            printf("West Officer: serving pending ambulance %d after K\n",
                   p->id_ambulancia_prioritaria);

            p->sentido_actual = ESTE_OESTE;
            pthread_cond_broadcast(&p->cond_puente);

            while (p->vehiculos_en_puente == 0)
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
            while (p->vehiculos_en_puente > 0)
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

            p->ambulancia_esperando      = 0;
            p->id_ambulancia_prioritaria = -1;
            p->sentido_actual            = -1;
            pthread_cond_broadcast(&p->cond_puente);
        }

        p->turno = 1;
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
    }

    return NULL;
}

/*  CONTROLADOR OFICIAL — SENTIDO ESTE -> OESTE  (turno 1)            */
void* controlador_oficial_este(void* arg) {
    Puente* p = (Puente*)arg;

    while (p->oficial_activo) {
        pthread_mutex_lock(&p->mutex_puente);

        /* Esperar mi turno (turno 1 = este) */
        while (p->turno != 1 && p->oficial_activo)
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

        if (!p->oficial_activo) { pthread_mutex_unlock(&p->mutex_puente); break; }

        /* --- Inicio de turno ESTE --- */
        p->sentido_actual       = ESTE_OESTE;
        p->k_pasados            = 0;
        p->ambulancia_esperando = 0;

        printf("East Officer: active turn (Ki=%d)\n", p->Ki_ESTE);
        pthread_cond_broadcast(&p->cond_puente);

        while (1) {
            /* Condición 1: se alcanzó el límite K */
            if (p->k_pasados >= p->Ki_ESTE) {
                printf("East Officer: K=%d reached, yielding turn\n", p->Ki_ESTE);
                break;
            }

            /* Condición 2: cola este vacía pero hay autos al oeste */
            if (!cola_tiene_autos(&cola_este) &&
                p->vehiculos_en_puente == 0   &&
                cola_tiene_autos(&cola_oeste)) {
                printf("East Officer: empty queue and bridge with cars at west, yielding turn\n");
                break;
            }

            /* Condición 3: ambulancia del lado contrario */
            if (p->ambulancia_esperando && p->sentido_ambulancia == OESTE_ESTE) {
                int k_guardado = p->k_pasados;

                p->sentido_actual = -1;
                pthread_cond_broadcast(&p->cond_puente);
                while (p->vehiculos_en_puente > 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

                p->sentido_actual = OESTE_ESTE;
                pthread_cond_broadcast(&p->cond_puente);

                while (p->vehiculos_en_puente == 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                while (p->vehiculos_en_puente > 0)
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

                p->ambulancia_esperando      = 0;
                p->id_ambulancia_prioritaria = -1;

                p->sentido_actual = ESTE_OESTE;
                p->k_pasados      = k_guardado;
                printf("East Officer: resuming turn (k=%d/%d)\n", k_guardado, p->Ki_ESTE);
                pthread_cond_broadcast(&p->cond_puente);
                continue;
            }

            /* Detectar ambulancia al lado contrario */
            if (!p->ambulancia_esperando) {
                pthread_mutex_lock(&cola_este.mutex);
                Nodo* frente_propio = cola_frente(&cola_este);
                int mi_frente_es_ambulancia = (frente_propio && frente_propio->tipo == AMBULANCIA);
                pthread_mutex_unlock(&cola_este.mutex);

                if (!mi_frente_es_ambulancia) {
                    pthread_mutex_lock(&cola_oeste.mutex);
                    Nodo* frente_contrario = cola_frente(&cola_oeste);
                    if (frente_contrario && frente_contrario->tipo == AMBULANCIA) {
                        p->ambulancia_esperando      = 1;
                        p->id_ambulancia_prioritaria = frente_contrario->id;
                        p->sentido_ambulancia        = OESTE_ESTE;
                        printf("East Officer detects ambulance %d waiting at WEST\n",
                               frente_contrario->id);
                        pthread_cond_broadcast(&p->cond_puente);
                    }
                    pthread_mutex_unlock(&cola_oeste.mutex);
                }
            }

            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }

        /* Cerrar el puente y vaciar antes de ceder */
        p->sentido_actual = -1;
        pthread_cond_broadcast(&p->cond_puente);
        while (p->vehiculos_en_puente > 0)
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

        /* Atender ambulancia pendiente que quedó tras alcanzar K */
        if (p->ambulancia_esperando && p->sentido_ambulancia == OESTE_ESTE) {
            printf("East Officer: serving pending ambulance %d after K\n",
                   p->id_ambulancia_prioritaria);

            p->sentido_actual = OESTE_ESTE;
            pthread_cond_broadcast(&p->cond_puente);

            while (p->vehiculos_en_puente == 0)
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
            while (p->vehiculos_en_puente > 0)
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);

            p->ambulancia_esperando      = 0;
            p->id_ambulancia_prioritaria = -1;
            p->sentido_actual            = -1;
            pthread_cond_broadcast(&p->cond_puente);
        }

        p->turno = 0;
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
    }

    return NULL;
}
