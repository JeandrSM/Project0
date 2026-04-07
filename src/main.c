#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <math.h>
#include <gtk/gtk.h>
#include "config.h"
#include "puente.h"
#include "vehiculo.h"
#include "cola.h"
void iniciar_gui();

Puente puente;

Cola cola_oeste;
Cola cola_este;

Configuracion* config;

int contador_id = 1;

double random_vel(double min,double max){
    return min + ((double)rand()/RAND_MAX)*(max-min);
}

double exponencial(double media){
    double r = (double)rand()/RAND_MAX;
    return -media * log(1-r);
}

void* generador_oeste(void* arg){
    while(1)
    {
        Vehiculo* v = malloc(sizeof(Vehiculo));

        v->id = __sync_fetch_and_add(&contador_id,1);

        v->sentido = OESTE_ESTE;

        double r = (double)rand()/RAND_MAX*100;

        if(r < config->porcentaje_ambulancias_oeste)
            v->tipo = AMBULANCIA;
        else
            v->tipo = NORMAL;

        v->velocidad = random_vel(
            config->velocidad_inf_oeste,
            config->velocidad_sup_oeste
        );

        v->puente = &puente;

        pthread_create(&v->thread,NULL,rutina_vehiculo,v);
        pthread_detach(v->thread);

        usleep((useconds_t)(exponencial(config->llegada_oeste)*1000000));
    }
}

void* generador_este(void* arg){
    while(1)
    {
        Vehiculo* v = malloc(sizeof(Vehiculo));

        v->id = __sync_fetch_and_add(&contador_id,1);

        v->sentido = ESTE_OESTE;

        double r = (double)rand()/RAND_MAX*100;

        if(r < config->porcentaje_ambulancias_este)
            v->tipo = AMBULANCIA;
        else
            v->tipo = NORMAL;

        v->velocidad = random_vel(
            config->velocidad_inf_este,
            config->velocidad_sup_este
        );

        v->puente = &puente;

        pthread_create(&v->thread,NULL,rutina_vehiculo,v);
        pthread_detach(v->thread);

        usleep((useconds_t)(exponencial(config->llegada_este)*1000000));
    }
}

void* monitor_puente(void* arg){
    while(1)
    {
        puente_imprimir(&puente);

        printf("\nQueue WEST<<<EAST: ");
        cola_imprimir(&cola_este);

        printf("\nQueue WEST>>>EAST: ");
        cola_imprimir(&cola_oeste);

        printf("\n");

        sleep(1);
    }
}

int main(){
    srand(time(NULL));

    config = leer_configuracion("config.txt");
    imprimir_configuracion(config);
    
    puente_init(&puente, config->longitud_puente, config->modo, config);
    cola_init(&cola_oeste);
    cola_init(&cola_este);

    pthread_t gen_oeste, gen_este, monitor;
    pthread_create(&gen_oeste, NULL, generador_oeste, NULL);
    pthread_create(&gen_este, NULL, generador_este, NULL);
    pthread_create(&monitor, NULL, monitor_puente, NULL);

    // Iniciar la GUI
    iniciar_gui();

    puente_destruir(&puente);
    liberar_configuracion(config);

    return 0;
}