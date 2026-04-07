#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"

Configuracion* leer_configuracion(const char* archivo) {
    FILE* fp = fopen(archivo, "r");
    if (!fp) {
        printf("Error: Could not open file %s\n", archivo);
        return NULL;
    }
    
    Configuracion* config = malloc(sizeof(Configuracion));
    char linea[256];
    char clave[128];
    double valor;
    
    
    while (fgets(linea, sizeof(linea), fp)) {
        if (linea[0] == '#' || linea[0] == '\n') continue;
        
        if (sscanf(linea, "%s = %lf", clave, &valor) == 2) {
            if (strcmp(clave, "bridge_length") == 0) {
                config->longitud_puente = valor;
                continue;
            }
            if (strcmp(clave, "mode") == 0) {
                config->modo = (ModoOperacion)(int)valor;
                continue;
            }
            if (strcmp(clave, "arrival_time_WEST") == 0) {
                config->llegada_oeste = valor;
                continue;
            }
            if (strcmp(clave, "arrival_time_EAST") == 0) {
                config->llegada_este = valor;
                continue;
            }
            if (strcmp(clave, "avg_speed_WEST") == 0) {
                config->velocidad_oeste = valor;
                continue;
            }
            if (strcmp(clave, "max_speed_WEST") == 0) {
                config->velocidad_sup_oeste = valor;
                continue;
            }
            if (strcmp(clave, "min_speed_WEST") == 0) {
                config->velocidad_inf_oeste = valor;
                continue;
            }
            if (strcmp(clave, "avg_speed_EAST") == 0) {
                config->velocidad_este = valor;
                continue;
            }
            if (strcmp(clave, "max_speed_EAST") == 0) {
                config->velocidad_sup_este = valor;
                continue;
            }
            if (strcmp(clave, "min_speed_EAST") == 0) {
                config->velocidad_inf_este = valor;
                continue;
            }
            if (strcmp(clave, "Ki_WEST") == 0) {
                config->ki_oeste = (int)valor;
                continue;
            }
            if (strcmp(clave, "Ki_EAST") == 0) {
                config->ki_este = (int)valor;
                continue;
            }
            if (strcmp(clave, "green_light_WEST") == 0) {
                config->semaforo_verde_oeste = (int)valor;
                continue;
            }
            if (strcmp(clave, "green_light_EAST") == 0) {
                config->semaforo_verde_este = (int)valor;
                continue;
            }
            if (strcmp(clave, "ambulance_percentage_WEST") == 0) {
                config->porcentaje_ambulancias_oeste = valor;
                continue;
            }
            if (strcmp(clave, "ambulance_percentage_EAST") == 0) {
                config->porcentaje_ambulancias_este = valor;
                continue;
            }
        }
    }
    
    fclose(fp);
    return config;
}

void imprimir_configuracion(Configuracion* config) {
    printf("\n=== BRIDGE CONFIGURATION ===\n");
    printf("Bridge length: %d \n", config->longitud_puente);
    printf("Operation mode: %d ", config->modo);
    
    switch(config->modo) {
        case MODO_CARNAGE:
            printf("(CARNAGE)\n");
            break;
        case MODO_SEMAFORO:
            printf("(TRAFFIC LIGHT)\n");
            break;
        case MODO_TRANSITO:
            printf("(TRANSIT)\n");
            break;
        default:
            printf("(ERROR)\n");
    }
    
    printf("\n--- Direction WEST -> EAST ---\n");
    printf("  Inter-arrival time: %.2f sec\n", config->llegada_oeste);
    printf("  Average speed: %.2f m/s\n", config->velocidad_oeste);
    printf("  Speed range: %.2f - %.2f m/s\n", 
           config->velocidad_inf_oeste, config->velocidad_sup_oeste);
    printf("  %% ambulances: %.2f%%\n", config->porcentaje_ambulancias_oeste);
    printf("  K (transit): %d\n", config->ki_oeste);
    printf("  Traffic light green time: %d sec\n", config->semaforo_verde_oeste);
    
    printf("\n--- Direction EAST -> WEST ---\n");
    printf("  Inter-arrival time: %.2f sec\n", config->llegada_este);
    printf("  Average speed: %.2f m/s\n", config->velocidad_este);
    printf("  Speed range: %.2f - %.2f m/s\n", 
           config->velocidad_inf_este, config->velocidad_sup_este);
    printf("  %% ambulances: %.2f%%\n", config->porcentaje_ambulancias_este);
    printf("  K (transit): %d\n", config->ki_este);
    printf("  Traffic light green time: %d sec\n", config->semaforo_verde_este);
    printf("==============================\n\n");
}

void liberar_configuracion(Configuracion* config) {
    if (config) {
        free(config);
    }
}
