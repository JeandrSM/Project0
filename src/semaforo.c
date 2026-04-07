#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "semaforo.h"
#include "puente.h"
#include "cola.h"
#include <unistd.h> 
extern Cola cola_oeste;
extern Cola cola_este;



void* controlador_semaforo_oeste(void* arg) {
    Puente* p = (Puente*)arg;
    
    while(p->semaforo_ejecutando) {
        pthread_mutex_lock(&p->mutex_puente);
        
        // Esperar mi turno
        while(p->turno_semaforo != 0 && p->semaforo_ejecutando) {
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
        
        if(!p->semaforo_ejecutando) {
            pthread_mutex_unlock(&p->mutex_puente);
            break;
        }
        
        // Cambiar a VERDE OESTE (el timer empieza AHORA)
        p->sentido_actual = OESTE_ESTE;
        printf("\nGREEN WEST->EAST (%d sec)\n", p->tiempo_verde_oeste);
        printf("RED EAST->WEST\n");
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
        
        int tiempo_restante = p->tiempo_verde_oeste;
        
        // EL TIEMPO CORRE DESDE EL PRINCIPIO
        for(int i = 0; i < p->tiempo_verde_oeste && p->semaforo_ejecutando; i++) {
            sleep(1);
            tiempo_restante--;
            
            // Verificar si hay ambulancia esperando en el otro lado
            pthread_mutex_lock(&cola_oeste.mutex);
            pthread_mutex_lock(&cola_este.mutex);
            Nodo* primero_este = cola_frente(&cola_este);
            pthread_mutex_unlock(&cola_este.mutex);
            pthread_mutex_unlock(&cola_oeste.mutex);
            
            pthread_mutex_lock(&p->mutex_puente);
            
            // Si hay ambulancia esperando en ESTE (rojo) y no estamos en modo ambulancia
            if(primero_este && primero_este->tipo == AMBULANCIA && !p->ambulancia_esperando) {
                printf("\nAMBULANCE %d waiting at EAST - Forcing early change\n", primero_este->id);
                p->ambulancia_esperando = 1;
                p->id_ambulancia_prioritaria = primero_este->id;
                p->sentido_ambulancia = ESTE_OESTE;
                
                // Cerrar el puente a nuevas entradas
                p->sentido_actual = -1;
                pthread_cond_broadcast(&p->cond_puente);
                
                // Esperar a que el puente se vacíe (los vehículos actuales terminan)
                while(p->vehiculos_en_puente > 0) {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                }
                
                // Cambiar sentido para la ambulancia
                p->sentido_actual = ESTE_OESTE;
                printf("Giving way to ambulance %d\n", primero_este->id);
                pthread_cond_broadcast(&p->cond_puente);
                pthread_mutex_unlock(&p->mutex_puente);
                
                // Esperar a que la ambulancia termine de cruzar
                int ambulancia_activa = 1;
                while(ambulancia_activa && p->semaforo_ejecutando) {
                    sleep(1);
                    
                    pthread_mutex_lock(&cola_oeste.mutex);
                    pthread_mutex_lock(&cola_este.mutex);
                    Nodo* primero_este_actual = cola_frente(&cola_este);
                    
                    if (!primero_este_actual || primero_este_actual->id != p->id_ambulancia_prioritaria) {
                        ambulancia_activa = 0;
                    }
                    
                    pthread_mutex_unlock(&cola_este.mutex);
                    pthread_mutex_unlock(&cola_oeste.mutex);
                }
                
                // Esperar a que la ambulancia salga del puente
                pthread_mutex_lock(&p->mutex_puente);
                while(p->vehiculos_en_puente > 0) {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                }
                
                // Restaurar mi turno (OESTE) con el tiempo restante
                p->sentido_actual = OESTE_ESTE;
                p->ambulancia_esperando = 0;
                p->id_ambulancia_prioritaria = -1;
                printf("Restoring GREEN WEST->EAST (remaining time: %d sec)\n", tiempo_restante);
                pthread_cond_broadcast(&p->cond_puente);
                pthread_mutex_unlock(&p->mutex_puente);
                
                break;  // Salir del for, continuaremos con el tiempo restante después
            }
            
            pthread_mutex_unlock(&p->mutex_puente);
        }
        
        // Si se atendió una ambulancia, el tiempo restante ya se mostró arriba
        // pero necesitamos esperar el resto del tiempo que quedaba
        
        // Cambiar de turno
        pthread_mutex_lock(&p->mutex_puente);
        
        // Cerrar el puente a nuevas entradas
        p->sentido_actual = -1;
        pthread_cond_broadcast(&p->cond_puente);
        
        // Esperar a que el puente se vacíe antes de cambiar de turno
        while(p->vehiculos_en_puente > 0) {
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
        
        p->turno_semaforo = 1;  // Pasar turno al ESTE
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
    }
    
    return NULL;
}

void* controlador_semaforo_este(void* arg) {
    Puente* p = (Puente*)arg;
    
    while(p->semaforo_ejecutando) {
        pthread_mutex_lock(&p->mutex_puente);
        
        // Esperar mi turno
        while(p->turno_semaforo != 1 && p->semaforo_ejecutando) {
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
        
        if(!p->semaforo_ejecutando) {
            pthread_mutex_unlock(&p->mutex_puente);
            break;
        }
        
        // Cambiar a VERDE ESTE (el timer empieza)
        p->sentido_actual = ESTE_OESTE;
        printf("\nGREEN EAST->WEST (%d sec)\n", p->tiempo_verde_este);
        printf("RED WEST->EAST\n");
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
        
        int tiempo_restante = p->tiempo_verde_este;
        
        // EL TIEMPO CORRE DESDE EL PRINCIPIO
        for(int i = 0; i < p->tiempo_verde_este && p->semaforo_ejecutando; i++) {
            sleep(1);
            tiempo_restante--;
            
            // Verificar si hay ambulancia esperando en el otro lado
            pthread_mutex_lock(&cola_oeste.mutex);
            pthread_mutex_lock(&cola_este.mutex);
            Nodo* primero_oeste = cola_frente(&cola_oeste);
            pthread_mutex_unlock(&cola_este.mutex);
            pthread_mutex_unlock(&cola_oeste.mutex);
            
            pthread_mutex_lock(&p->mutex_puente);
            
            // Si hay ambulancia esperando en OESTE (rojo) y no estamos en modo ambulancia
            if(primero_oeste && primero_oeste->tipo == AMBULANCIA && !p->ambulancia_esperando) {
                printf("\nAMBULANCE %d waiting at WEST - Forcing early change\n", primero_oeste->id);
                p->ambulancia_esperando = 1;
                p->id_ambulancia_prioritaria = primero_oeste->id;
                p->sentido_ambulancia = OESTE_ESTE;
                
                // Cerrar el puente a nuevas entradas
                p->sentido_actual = -1;
                pthread_cond_broadcast(&p->cond_puente);
                
                // Esperar a que el puente se vacíe
                while(p->vehiculos_en_puente > 0) {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                }
                
                // Cambiar sentido para la ambulancia
                p->sentido_actual = OESTE_ESTE;
                printf("Giving way to ambulance %d\n", primero_oeste->id);
                pthread_cond_broadcast(&p->cond_puente);
                pthread_mutex_unlock(&p->mutex_puente);
                
                // Esperar a que la ambulancia termine de cruzar
                int ambulancia_activa = 1;
                while(ambulancia_activa && p->semaforo_ejecutando) {
                    sleep(1);
                    
                    pthread_mutex_lock(&cola_oeste.mutex);
                    pthread_mutex_lock(&cola_este.mutex);
                    Nodo* primero_oeste_actual = cola_frente(&cola_oeste);
                    
                    if (!primero_oeste_actual || primero_oeste_actual->id != p->id_ambulancia_prioritaria) {
                        ambulancia_activa = 0;
                    }
                    
                    pthread_mutex_unlock(&cola_este.mutex);
                    pthread_mutex_unlock(&cola_oeste.mutex);
                }
                
                // Esperar a que la ambulancia salga del puente
                pthread_mutex_lock(&p->mutex_puente);
                while(p->vehiculos_en_puente > 0) {
                    pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
                }
                
                // Restaurar mi turno (ESTE) con el tiempo restante
                p->sentido_actual = ESTE_OESTE;
                p->ambulancia_esperando = 0;
                p->id_ambulancia_prioritaria = -1;
                printf("Restoring GREEN EAST->WEST (remaining time: %d sec)\n", tiempo_restante);
                pthread_cond_broadcast(&p->cond_puente);
                pthread_mutex_unlock(&p->mutex_puente);
                
                break;  // Salir del for
            }
            
            pthread_mutex_unlock(&p->mutex_puente);
        }
        
        // Cambiar de turno
        pthread_mutex_lock(&p->mutex_puente);
        
        // Cerrar el puente a nuevas entradas
        p->sentido_actual = -1;
        pthread_cond_broadcast(&p->cond_puente);
        
        // Esperar a que el puente se vacíe antes de cambiar de turno
        while(p->vehiculos_en_puente > 0) {
            pthread_cond_wait(&p->cond_puente, &p->mutex_puente);
        }
        
        p->turno_semaforo = 0;  // Pasar turno al OESTE
        pthread_cond_broadcast(&p->cond_puente);
        pthread_mutex_unlock(&p->mutex_puente);
    }
    
    return NULL;
}