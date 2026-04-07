#include <stdio.h>
#include <stdlib.h>
#include "cola.h"

void cola_init(Cola* c)
{
    c->frente = NULL;
    c->final = NULL;
    c->tamano = 0;

    pthread_mutex_init(&c->mutex,NULL);
}

void cola_push(Cola* c,int id,TipoVehiculo tipo,Sentido sentido)
{
    Nodo* nuevo = malloc(sizeof(Nodo));

    nuevo->id = id;
    nuevo->tipo = tipo;
    nuevo->sentido = sentido;
    nuevo->siguiente = NULL;

    pthread_mutex_lock(&c->mutex);

    if(c->final == NULL)
    {
        c->frente = nuevo;
        c->final = nuevo;
    }
    else
    {
        c->final->siguiente = nuevo;
        c->final = nuevo;
    }

    c->tamano++;

    pthread_mutex_unlock(&c->mutex);
}

Nodo* cola_pop(Cola* c)
{
    pthread_mutex_lock(&c->mutex);

    if(c->frente == NULL)
    {
        pthread_mutex_unlock(&c->mutex);
        return NULL;
    }

    Nodo* temp = c->frente;

    c->frente = temp->siguiente;

    if(c->frente == NULL)
        c->final = NULL;

    c->tamano--;

    pthread_mutex_unlock(&c->mutex);

    return temp;
}

Nodo* cola_frente(Cola* c)
{
    Nodo* temp = c->frente;
    return temp;
}

int cola_vacia(Cola* c)
{
    pthread_mutex_lock(&c->mutex);

    int vacia = (c->frente == NULL);

    pthread_mutex_unlock(&c->mutex);

    return vacia;
}

void cola_imprimir(Cola* c)
{
    pthread_mutex_lock(&c->mutex);

    Nodo* actual = c->frente;

    if(actual == NULL)
    {
        printf("empty");
    }
    else
    {
        while(actual)
        {
            printf("%d",actual->id);

            if(actual->tipo == AMBULANCIA)
                printf("(A)");

            if(actual->siguiente)
                printf(", ");

            actual = actual->siguiente;
        }
    }

    pthread_mutex_unlock(&c->mutex);
}