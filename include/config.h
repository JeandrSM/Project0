#ifndef CONFIG_H
#define CONFIG_H

// Sentidos posibles
typedef enum {
    ESTE_OESTE,
    OESTE_ESTE,
} Sentido;

// Tipos de vehículo
typedef enum {
    NORMAL,
    AMBULANCIA
} TipoVehiculo;

// Modos de operación
typedef enum {
    MODO_CARNAGE = 1,
    MODO_SEMAFORO = 2,
    MODO_TRANSITO = 3
} ModoOperacion;

// Configuración global
typedef struct {
    // Puente
    int longitud_puente;
    ModoOperacion modo;
    
    // Sentido OESTE -> ESTE
    double llegada_oeste;           // media llegadas
    double velocidad_oeste;          // velocidad promedio
    double velocidad_inf_oeste;         // velocidad mínima
    double velocidad_sup_oeste;         // velocidad máxima
    double porcentaje_ambulancias_oeste; // 0-100
    int ki_oeste;                    // K para modo tránsito
    int semaforo_verde_oeste;        // tiempo verde semáforo
    
    // Sentido ESTE -> OESTE
    double llegada_este;            // media llegadas
    double velocidad_este;           // velocidad promedio
    double velocidad_inf_este;          // velocidad mínima
    double velocidad_sup_este;          // velocidad máxima
    double porcentaje_ambulancias_este; // 0-100
    int ki_este;                     // K para modo tránsito
    int semaforo_verde_este;         // tiempo verde semáforo
    
} Configuracion;

Configuracion* leer_configuracion(const char* archivo);
void imprimir_configuracion(Configuracion* config);
void liberar_configuracion(Configuracion* config);

#endif