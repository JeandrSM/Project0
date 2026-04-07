#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "puente.h"
#include "oficial.h"
#include "semaforo.h"
#include "cola.h"

extern Cola cola_oeste;
extern Cola cola_este;

void puente_init(Puente* p, int longitud, ModoOperacion modo, Configuracion* config) {
    p->longitud = longitud;
    p->posiciones = malloc(sizeof(int) * longitud);
    p->mutex_pos = malloc(sizeof(pthread_mutex_t) * longitud);
    p->cond_pos = malloc(sizeof(pthread_cond_t) * longitud); 
    p->modo = modo;
    p->ambulancia_esperando = 0;
    p->id_ambulancia_prioritaria = -1;

    for(int i = 0; i < longitud; i++) {
        p->posiciones[i] = -1; 
        pthread_mutex_init(&p->mutex_pos[i], NULL);
         pthread_cond_init(&p->cond_pos[i], NULL);  // Inicializar cada condition
    }
    
    p->vehiculos_en_puente = 0;
    p->sentido_actual = -1;  // Sentido inicial
    pthread_mutex_init(&p->mutex_puente, NULL);
    pthread_cond_init(&p->cond_puente, NULL);
    
    if(modo == MODO_SEMAFORO) {
        p->semaforo_ejecutando = 1;
        p->turno_semaforo = 0;  // OESTE primero
        p->tiempo_verde_oeste = config->semaforo_verde_oeste;
        p->tiempo_verde_este = config->semaforo_verde_este;
        
        pthread_create(&p->hilo_semaforo_oeste, NULL, controlador_semaforo_oeste, p);
        pthread_create(&p->hilo_semaforo_este, NULL, controlador_semaforo_este, p);
        printf("Traffic Light Mode\n");
        }

    if(modo == MODO_TRANSITO){
        p->Ki_ESTE = config->ki_este;
        p->Ki_OESTE = config->ki_oeste;
        p->oficial_activo = 1;
        p->k_pasados = 0;
        p->turno=0;
        pthread_create(&p->h_oficial_oeste, NULL, controlador_oficial_oeste, p);
        pthread_create(&p->h_oficial_este, NULL, controlador_oficial_este ,p);
        printf("Transit Officer Mode\n");
    }
}

void puente_destruir(Puente* p) {
    if(p->modo == MODO_SEMAFORO) {
        p->semaforo_ejecutando = 0;
        
        pthread_mutex_lock(&p->mutex_puente);
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
        
        pthread_join(p->hilo_semaforo_oeste, NULL);
        pthread_join(p->hilo_semaforo_este, NULL);
    }
    
    if(p->modo == MODO_TRANSITO){
        p->oficial_activo = 0;
        
        pthread_mutex_lock(&p->mutex_puente);
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);

        pthread_join(p->h_oficial_oeste, NULL);
        pthread_join(p->h_oficial_este, NULL);
    }
    
    
    for(int i = 0; i < p->longitud; i++){
        pthread_mutex_destroy(&p->mutex_pos[i]);
        pthread_cond_destroy(&p->cond_pos[i]);}
    
    free(p->posiciones);
    free(p->mutex_pos);
    free(p->cond_pos);
    pthread_mutex_destroy(&p->mutex_puente);
    pthread_cond_destroy(&p->cond_puente);
}

void puente_entrar(Puente* p, int id, Sentido dir, TipoVehiculo tipo) {
    pthread_mutex_lock(&p->mutex_puente);
    Cola* cola;
    if(dir == OESTE_ESTE) cola = &cola_oeste;
    else cola = &cola_este;
    
    while(1) {
        pthread_mutex_lock(&cola->mutex);
        Nodo* frente = cola_frente(cola);
        pthread_mutex_unlock(&cola->mutex);
     
        if(p->modo == MODO_CARNAGE) {
            if(tipo == AMBULANCIA && frente && frente->id == id) {
                // Si la ambulancia es la primera en su cola
                if(p->sentido_actual != dir && p->vehiculos_en_puente > 0) {
                    // Activar señal de ambulancia esperando
                    if(!p->ambulancia_esperando) {
                        p->ambulancia_esperando = 1;
                        p->id_ambulancia_prioritaria = id;
                        p->sentido_ambulancia = dir;
                        printf("AMBULANCE %d waiting\n", id);
                    }

                    // Esperar a que el puente se vacíe
                    while(p->vehiculos_en_puente > 0) {
                        pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                    }
                    // Puente vacío, la ambulancia puede pasar
                    p->sentido_actual = dir;
                    p->ambulancia_esperando = 0;
                    p->id_ambulancia_prioritaria = -1;
                    printf("AMBULANCE %d crossing with priority\n", id);
                    break;
                }
                // Si el puente está vacío o en el mismo sentido, pasar directamente
                else {
                    if(p->vehiculos_en_puente == 0) {
                        p->sentido_actual = dir;
                    }
                    break;
                }
            }
            
            // Verificar si hay ambulancia esperando
            if(p->ambulancia_esperando) {
                // Hay una ambulancia esperando, los vehículos normales no pueden pasar
                // Esperar a que la ambulancia termine
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                continue;
            }
            
            // Entrar el primer vehículo
            if(p->vehiculos_en_puente == 0) {
                if(frente && frente->id == id) {
                    p->sentido_actual = dir;
                    break;
                } else {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                    continue;
                }
            }
            
            // Mismo sentido
            if(p->sentido_actual == dir) {
                if(frente && frente->id == id) {
                    break;  // Soy el primero, puedo entrar
                } else {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                    continue;
                }
            }
            
            // Sentido contrario
            if(p->sentido_actual != dir && p->vehiculos_en_puente > 0) {
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                continue;
            }
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }

        if (p->modo == MODO_SEMAFORO){
                // Si estamos en modo AMBOS ROJOS (-1), NADIE puede pasar
            if (p->sentido_actual == -1){
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                continue;
            }

            // Verificar si hay ambulancia esperando
            if (p->ambulancia_esperando){
                // Si soy la ambulancia prioritaria y el semáforo está en mi sentido
                if (tipo == AMBULANCIA && id == p->id_ambulancia_prioritaria && p->sentido_actual == dir){
                    if (frente && frente->id == id){
                        printf("Priority ambulance %d crossing\n", id);
                        break;
                    }
                }
                // Si no soy la ambulancia prioritaria, espero
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                continue;
            }

            // Comportamiento normal
            if (p->sentido_actual == dir){
                if (frente && frente->id == id){
                    printf("Vehicle %d passes (%s)\n",
                        id, dir == OESTE_ESTE ? "WEST->EAST" : "EAST->WEST");
                    break;
                }
            }
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
        if(p->modo == MODO_TRANSITO){
            if(tipo == AMBULANCIA && frente && frente->id == id && p->sentido_actual != dir && p->sentido_actual != -1 && !p->ambulancia_esperando){
                p->ambulancia_esperando      = 1;
                p->id_ambulancia_prioritaria = id;
                p->sentido_ambulancia        = dir;
                printf("Ambulance %d requests priority [%s] — interrupting turn\n",id, dir == OESTE_ESTE ? "WEST>>>EAST" : "WEST<<<EAST");
                pthread_cond_broadcast(&p->cond_puente);   // despertar al oficial
            }

                /* Puente cerrado entre turnos — nadie entra */
            if(p->sentido_actual == -1){
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                continue;
            }
            // Si hay ambulancia prioritaria esperando, solo ella puede entrar
            if(p->ambulancia_esperando){
                if(tipo == AMBULANCIA && p->sentido_actual == dir && frente && frente->id == id){
                    /* La ambulancia no cuenta para el K del turno normal */
                    pthread_cond_broadcast(&p->cond_puente);
                    break;
                }
            // Todos los demás bloquean
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
            continue;
            }
            // Flujo normal: el sentido coincide y soy primero de mi cola
            if(p->sentido_actual == dir){
                if(frente && frente->id == id){
                int ki_actual = (dir == OESTE_ESTE) ? p->Ki_OESTE : p->Ki_ESTE;
                if(p->k_pasados >= ki_actual){
                    // El cupo de este turno está lleno.
                    // Me bloqueo y espero que el oficial abra el próximo turno.
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                    continue;
                }
                if(tipo != AMBULANCIA) p->k_pasados++;
                    /* Despertar al oficial para que evalúe si ya se alcanzó K */
                    pthread_cond_broadcast(&p->cond_puente);
                    break;
                }
                }
                pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
    }
    
    p->vehiculos_en_puente++;  //Entra al puente
    Nodo* mi_nodo = cola_pop(cola);  //Se borra de la cola
    if (mi_nodo) {
        free(mi_nodo);
    }
    
    //Si hago "pthread_mutex_unlock(&p->mutex_puente);" aquí, otro auto le puede adelantar, es mejor que el vehiculo
                                                                // primero fije su posicion
    // Mostrar información del semáforo
    if(p->modo == MODO_SEMAFORO) {
        printf("Vehicle %d crossing in direction %s (green)\n", 
               id, dir == OESTE_ESTE ? "WEST->EAST" : "EAST->WEST");
    }
    
}

void puente_salir(Puente* p) {
    pthread_mutex_lock(&p->mutex_puente);
    p->vehiculos_en_puente--;
    printf("Vehicle exits, %d remaining on bridge\n", p->vehiculos_en_puente);
    pthread_cond_broadcast(&p->cond_puente);
    pthread_mutex_unlock(&p->mutex_puente);
}

void puente_mover(Puente* p, int id, Sentido dir, double velocidad) {
    int pos_actual;
    
    // Determinar posición inicial
    if(dir == OESTE_ESTE) {
        pos_actual = 0;
    } else {
        pos_actual = p->longitud - 1;
    }
    
    // ========== ENTRAR AL PUENTE ==========
    pthread_mutex_lock(&p->mutex_pos[pos_actual]);
    while(p->posiciones[pos_actual] != -1) {
        pthread_cond_wait(&p->cond_pos[pos_actual], &p->mutex_pos[pos_actual]);
    }
    
    p->posiciones[pos_actual] = id;
    pthread_mutex_unlock(&p->mutex_pos[pos_actual]);
    
    // Liberar el mutex del puente
    pthread_mutex_unlock(&p->mutex_puente);
    
    printf("Vehicle %d (%s) begins crossing at position %d\n", 
       id,
       dir == OESTE_ESTE ? "WEST->EAST" : "EAST->WEST",
       pos_actual);
    

    while(1) {
        int siguiente = (dir == OESTE_ESTE) ? pos_actual + 1 : pos_actual - 1;
        
        // Verificar si llegó al final
        if(siguiente < 0 || siguiente >= p->longitud) {
            // Liberar la última posición
            pthread_mutex_lock(&p->mutex_pos[pos_actual]);
            p->posiciones[pos_actual] = -1;
            pthread_cond_signal(&p->cond_pos[pos_actual]);  // Despertar a quien espera
            pthread_mutex_unlock(&p->mutex_pos[pos_actual]);
            break;
        }
        
        usleep((useconds_t)(1000000 / velocidad));
        
        pthread_mutex_lock(&p->mutex_pos[siguiente]);
        while(p->posiciones[siguiente] != -1) {
            pthread_cond_wait(&p->cond_pos[siguiente], &p->mutex_pos[siguiente]);
        }
        
        // Mover a la siguiente posición
        pthread_mutex_lock(&p->mutex_pos[pos_actual]);
        p->posiciones[siguiente] = id;
        p->posiciones[pos_actual] = -1;
        
        // Despertar a quien pueda estar esperando la posición anterior
        pthread_cond_signal(&p->cond_pos[pos_actual]);
        pthread_mutex_unlock(&p->mutex_pos[pos_actual]);
        pthread_mutex_unlock(&p->mutex_pos[siguiente]);
        
        pos_actual = siguiente;
    }
    
    printf("Vehicle %d finished crossing\n", id);
}


void puente_imprimir(Puente* p)
{
    printf("\nDirection: ");

    if(p->sentido_actual == OESTE_ESTE)
        printf("WEST>>>EAST\n");
    else if(p->sentido_actual==-1) 
        printf("Road closed\n");
    else
        printf("WEST<<<EAST\n");

    /* imprimir vehiculos */
    for(int i = 0; i < p->longitud; i++)
    {
        if(p->posiciones[i] == -1)
            printf("_ ");
        else
            printf("%d ", p->posiciones[i]);
    }

    printf("\n");

    printf("\nWest                East\n");
}
