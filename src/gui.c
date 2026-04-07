#include <gtk/gtk.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include "config.h"
#include "puente.h"
#include "cola.h"

extern Puente puente;
extern Cola cola_oeste, cola_este;
extern Configuracion* config;

typedef struct MapaVehiculo {
    int id;
    TipoVehiculo tipo;
    struct MapaVehiculo* siguiente;
} MapaVehiculo;

MapaVehiculo* mapa_vehiculos = NULL;
pthread_mutex_t mapa_mutex = PTHREAD_MUTEX_INITIALIZER;

void agregar_vehiculo_al_mapa(int id, TipoVehiculo tipo) {
    pthread_mutex_lock(&mapa_mutex);
    MapaVehiculo* nuevo = malloc(sizeof(MapaVehiculo));
    if(nuevo) {
        nuevo->id = id;
        nuevo->tipo = tipo;
        nuevo->siguiente = mapa_vehiculos;
        mapa_vehiculos = nuevo;
    }
    pthread_mutex_unlock(&mapa_mutex);
}

void quitar_vehiculo_del_mapa(int id) {
    pthread_mutex_lock(&mapa_mutex);
    MapaVehiculo* actual = mapa_vehiculos;
    MapaVehiculo* anterior = NULL;

    while(actual) {
        if(actual->id == id) {
            if(anterior)
                anterior->siguiente = actual->siguiente;
            else
                mapa_vehiculos = actual->siguiente;

            free(actual);
            break;
        }
        anterior = actual;
        actual = actual->siguiente;
    }
    pthread_mutex_unlock(&mapa_mutex);
}

TipoVehiculo obtener_tipo_vehiculo(int id) {
    pthread_mutex_lock(&mapa_mutex);
    MapaVehiculo* actual = mapa_vehiculos;

    while(actual) {
        if(actual->id == id) {
            pthread_mutex_unlock(&mapa_mutex);
            return actual->tipo;
        }
        actual = actual->siguiente;
    }

    pthread_mutex_unlock(&mapa_mutex);
    return NORMAL;
}

GtkWidget *drawing_area;
GtkWidget *info_label;
GtkWidget *stats_label;
GtkWidget *config_label_west;
GtkWidget *config_label_east;
GtkWidget *general_config_label;
GtkWidget *transit_info_label;

// Función para dibujar un semáforo con 2 luces (rojo/verde)
void dibujar_semaforo(cairo_t *cr, int x, int y, int radio, int verde, int rojo, const char* texto) {
    int luz_radio = radio / 2;
    int offset = luz_radio + 5;
    
    // Fondo del semáforo
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_rectangle(cr, x - radio, y - radio, radio * 2, radio * 2.5);
    cairo_fill(cr);
    cairo_stroke(cr);
    
    // Luz ROJA (arriba)
    if(rojo)
        cairo_set_source_rgb(cr, 1, 0.2, 0.2);
    else
        cairo_set_source_rgb(cr, 0.4, 0.1, 0.1);
    cairo_arc(cr, x, y - offset, luz_radio, 0, 2 * G_PI);
    cairo_fill(cr);
    
    // Luz VERDE (abajo)
    if(verde)
        cairo_set_source_rgb(cr, 0.2, 0.9, 0.2);
    else
        cairo_set_source_rgb(cr, 0.1, 0.4, 0.1);
    cairo_arc(cr, x, y + offset, luz_radio, 0, 2 * G_PI);
    cairo_fill(cr);
    
    // Texto
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_font_size(cr, 12);
    cairo_move_to(cr, x - 25, y + radio + 15);
    cairo_show_text(cr, texto);
}

// Función para dibujar el indicador de K restantes (grande)
void dibujar_k_restante(cairo_t *cr, int x, int y, int radio, int k_actual, int k_max, const char* texto) {
    int k_restantes = k_actual;
    
    // Círculo de fondo
    cairo_set_source_rgb(cr, 0.1, 0.1, 0.2);
    cairo_arc(cr, x, y, radio, 0, 2 * G_PI);
    cairo_fill(cr);
    cairo_stroke(cr);
    
    // Borde del círculo
    cairo_set_source_rgb(cr, 0.8, 0.8, 0.8);
    cairo_set_line_width(cr, 3);
    cairo_arc(cr, x, y, radio, 0, 2 * G_PI);
    cairo_stroke(cr);
    
    // Número grande de K restantes
    char k_text[10];
    sprintf(k_text, "%d", k_restantes);
    
    cairo_set_source_rgb(cr, 1, 0.8, 0.2);
    cairo_set_font_size(cr, radio * 0.8);
    cairo_move_to(cr, x - radio * 0.4, y + radio * 0.3);
    cairo_show_text(cr, k_text);
    
    // Texto pequeño debajo
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_font_size(cr, 12);
    cairo_move_to(cr, x - 30, y + radio + 15);
    cairo_show_text(cr, texto);
    
    // Mostrar también K actual / K max pequeño
    char progress_text[30];
    sprintf(progress_text, "%d/%d", k_actual, k_max);
    cairo_set_font_size(cr, 10);
    cairo_move_to(cr, x - 25, y + radio + 30);
    cairo_show_text(cr, progress_text);
}

static gboolean on_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);

    int py = h/2 - 80;
    int ph = 100;
    int seg_w = (w - 200) / puente.longitud;

    // Fondo
    cairo_set_source_rgb(cr, 0.3, 0.3, 0.4);
    cairo_paint(cr);

    // ================= PUENTE =================
    cairo_set_source_rgb(cr, 0.6, 0.6, 0.6);
    cairo_rectangle(cr, 100, py, w - 200, ph);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_set_line_width(cr, 2);
    cairo_rectangle(cr, 100, py, w - 200, ph);
    cairo_stroke(cr);

    // Segmentos
    cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
    cairo_set_line_width(cr, 1);
    for(int i = 1; i < puente.longitud; i++) {
        cairo_move_to(cr, 100 + i * seg_w, py);
        cairo_line_to(cr, 100 + i * seg_w, py + ph);
        cairo_stroke(cr);
    }

    // Vehículos
    for(int i = 0; i < puente.longitud; i++) {
        if(puente.posiciones[i] != -1) {
            int x = 100 + i * seg_w;
            int id = puente.posiciones[i];
            TipoVehiculo tipo = obtener_tipo_vehiculo(id);

            if(tipo == AMBULANCIA)
                cairo_set_source_rgb(cr, 0.9, 0.2, 0.2);
            else
                cairo_set_source_rgb(cr, 0.2, 0.6, 0.8);

            cairo_arc(cr, x + seg_w/2, py + ph/2, ph/3, 0, 2 * G_PI);
            cairo_fill(cr);

            char id_str[10];
            sprintf(id_str, "%d", id);

            cairo_set_source_rgb(cr, 1, 1, 1);
            cairo_set_font_size(cr, 12);
            cairo_move_to(cr, x + seg_w/2 - 8, py + ph/2 + 5);
            cairo_show_text(cr, id_str);
            
        }
    }

    // ================= SEMÁFOROS O K RESTANTES =================
    pthread_mutex_lock(&puente.mutex_puente);
    int sentido = puente.sentido_actual;
    int ambulancia = puente.ambulancia_esperando;
    int modo = puente.modo;
    int k_pasados = puente.k_pasados;
    int ki_oeste = puente.Ki_OESTE;
    int ki_este = puente.Ki_ESTE;
    pthread_mutex_unlock(&puente.mutex_puente);
    
    int sem_y = py - 80;
    int sem_radio = 45;  // Un poco más grande para los números
    
    if(modo == MODO_SEMAFORO) {
        // Dibujar semáforos
        int verde_oeste = (!puente.turno_semaforo);
        int rojo_oeste = (puente.turno_semaforo);
        dibujar_semaforo(cr, 130, sem_y, sem_radio, verde_oeste, rojo_oeste, "WEST");
        
        int verde_este = (puente.turno_semaforo);
        int rojo_este = (!puente.turno_semaforo);
        dibujar_semaforo(cr, w - 130, sem_y, sem_radio, verde_este, rojo_este, "EAST");
    } 
    else if(modo == MODO_TRANSITO) {

        // K restantes para OESTE (cuando está activo o para mostrar)
        int k_restantes_oeste = (ki_oeste > 0) ? ki_oeste - k_pasados : 0;
        if(k_restantes_oeste < 0) k_restantes_oeste = 0;
        
        // K restantes para ESTE (cuando está activo o para mostrar)
        int k_restantes_este = (ki_este > 0) ? ki_este - k_pasados : 0;
        if(k_restantes_este < 0) k_restantes_este = 0;
        
        // Si el puente está activo en alguna dirección, mostrar el K restante de esa dirección
        if(sentido == OESTE_ESTE || !puente.turno) {
            // Turno OESTE activo
            dibujar_k_restante(cr, 130, sem_y, sem_radio, k_pasados, ki_oeste, "WEST REMAINING");
            dibujar_k_restante(cr, w - 130, sem_y, sem_radio, 0, ki_este, "EAST REMAINING");

            
        } 
        else if(sentido == ESTE_OESTE || puente.turno) {
            // Turno ESTE activo
            dibujar_k_restante(cr, w - 130, sem_y, sem_radio, k_pasados, ki_este, "EAST REMAINING");
            dibujar_k_restante(cr, 130, sem_y, sem_radio, 0, ki_oeste, "WEST REMAINING");
            
        }
    }
    
    
    // ================= COLAS =================
    int cola_width = 180;
    int cola_height = 100;
    int cola_y = py + ph + 20;
    
    // Cola OESTE
    cairo_set_source_rgb(cr, 0.9, 0.9, 0.8);
    cairo_rectangle(cr, 20, cola_y, cola_width, cola_height);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_rectangle(cr, 20, cola_y, cola_width, cola_height);
    cairo_stroke(cr);
    
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_set_font_size(cr, 12);
    cairo_move_to(cr, 25, cola_y + 25);
    cairo_show_text(cr, "WEST QUEUE →");
    
    // Mostrar vehículos cola OESTE
    pthread_mutex_lock(&cola_oeste.mutex);
    char cola_o_text[200] = "";
    int count = 0;
    Nodo* nodo = cola_oeste.frente;
    while(nodo && count < 8) {
        char temp[25];
        if(nodo->tipo == AMBULANCIA)
            sprintf(temp, "[%d A] ", nodo->id);
        else
            sprintf(temp, "%d ", nodo->id);
        strcat(cola_o_text, temp);
        nodo = nodo->siguiente;
        count++;
    }
    if(count == 0) strcpy(cola_o_text, "empty");
    pthread_mutex_unlock(&cola_oeste.mutex);
    
    cairo_move_to(cr, 25, cola_y + 55);
    cairo_show_text(cr, cola_o_text);
    
    // Cola ESTE
    cairo_set_source_rgb(cr, 0.9, 0.9, 0.8);
    cairo_rectangle(cr, w - cola_width - 20, cola_y, cola_width, cola_height);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_rectangle(cr, w - cola_width - 20, cola_y, cola_width, cola_height);
    cairo_stroke(cr);
    
    cairo_move_to(cr, w - cola_width - 15, cola_y + 25);
    cairo_show_text(cr, "← EAST QUEUE");
    
    // Mostrar vehículos cola ESTE
    pthread_mutex_lock(&cola_este.mutex);
    char cola_e_text[200] = "";
    count = 0;
    nodo = cola_este.frente;
    while(nodo && count < 8) {
        char temp[25];
        if(nodo->tipo == AMBULANCIA)
            sprintf(temp, "[%d A] ", nodo->id);
        else
            sprintf(temp, "%d ", nodo->id);
        strcat(cola_e_text, temp);
        nodo = nodo->siguiente;
        count++;
    }
    if(count == 0) strcpy(cola_e_text, "empty");
    pthread_mutex_unlock(&cola_este.mutex);
    
    cairo_move_to(cr, w - cola_width - 15, cola_y + 55);
    cairo_show_text(cr, cola_e_text);
    
    // ================= INFO ADICIONAL =================
    if(ambulancia && modo == MODO_SEMAFORO) {
        cairo_set_source_rgb(cr, 1, 0, 0);
        cairo_set_font_size(cr, 16);
        cairo_move_to(cr, w/2 - 130, py - 100);
        cairo_show_text(cr, "PRIORITY AMBULANCE");
        
        static int frame = 0;
        frame++;
        if(frame % 30 < 15) {
            cairo_set_source_rgb(cr, 1, 0.5, 0);
            cairo_arc(cr, w/2, py - 70, 12, 0, 2 * G_PI);
            cairo_fill(cr);
        }
    }
    
    // Mostrar estado del puente
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_font_size(cr, 14);
    char bridge_text[200];
    pthread_mutex_lock(&puente.mutex_puente);
    sprintf(bridge_text,
            "Vehicles on bridge: %d | Direction: %s",
            puente.vehiculos_en_puente,
            puente.sentido_actual == OESTE_ESTE ? "WEST → EAST" :
            (puente.sentido_actual == ESTE_OESTE ? "EAST → WEST" : "CLOSED"));
    pthread_mutex_unlock(&puente.mutex_puente);
    cairo_move_to(cr, w/2 - 150, py - 40);
    cairo_show_text(cr, bridge_text);
    
    return FALSE;
}

// Función para actualizar los labels de configuración
void actualizar_labels_configuracion() {
    char config_west[500];
    char config_east[500];
    char general_config[500];
    
    // Configuración OESTE
    sprintf(config_west,
            "Arrival time: %.2f sec\n"
            "Avg speed: %.2f m/s\n"
            "Speed range: %.2f - %.2f m/s\n"
            "Ambulance %%: %.2f%%\n"
            "K (transit): %d\n"
            "Green light: %d sec",
            config->llegada_oeste,
            config->velocidad_oeste,
            config->velocidad_inf_oeste,
            config->velocidad_sup_oeste,
            config->porcentaje_ambulancias_oeste,
            config->ki_oeste,
            config->semaforo_verde_oeste);
    
    // Configuración ESTE
    sprintf(config_east,
            "Arrival time: %.2f sec\n"
            "Avg speed: %.2f m/s\n"
            "Speed range: %.2f - %.2f m/s\n"
            "Ambulance %%: %.2f%%\n"
            "K (transit): %d\n"
            "Green light: %d sec",
            config->llegada_este,
            config->velocidad_este,
            config->velocidad_inf_este,
            config->velocidad_sup_este,
            config->porcentaje_ambulancias_este,
            config->ki_este,
            config->semaforo_verde_este);
    
    // Configuración general
    char modo_str[30];
    switch(config->modo) {
        case MODO_CARNAGE: sprintf(modo_str, "CARNAGE"); break;
        case MODO_SEMAFORO: sprintf(modo_str, "TRAFFIC LIGHT"); break;
        case MODO_TRANSITO: sprintf(modo_str, "TRANSIT"); break;
        default: sprintf(modo_str, "UNKNOWN");
    }
    
    sprintf(general_config,
            "Bridge length: %d\n"
            "Operation mode: %s",
            config->longitud_puente,
            modo_str);
    
    gtk_label_set_text(GTK_LABEL(config_label_west), config_west);
    gtk_label_set_text(GTK_LABEL(config_label_east), config_east);
    gtk_label_set_text(GTK_LABEL(general_config_label), general_config);
}

static gboolean update_info(gpointer data) {
    char info_text[500];
    
    pthread_mutex_lock(&puente.mutex_puente);
    
    if(puente.modo == MODO_TRANSITO) {
        
        if(puente.sentido_actual == -1) {
            sprintf(info_text,
                    "TRANSIT MODE | Direction: %s | Vehicles: %d | %s",
                    puente.turno == 0 ? "WEST→EAST" : "EAST→WEST",
                    puente.vehiculos_en_puente,
                    puente.ambulancia_esperando ? "AMBULANCE WAITING" : "");
        } else {
            sprintf(info_text,
                    "TRANSIT MODE | Direction: %s | Vehicles: %d | %s",
                    puente.sentido_actual == OESTE_ESTE ? "WEST→EAST" : "EAST→WEST",
                    puente.vehiculos_en_puente,
                    puente.ambulancia_esperando ? "AMBULANCE WAITING" : "");
        }
    } else if(puente.modo == MODO_SEMAFORO) {
        sprintf(info_text,
                "TRAFFIC LIGHT MODE | Direction: %s | Vehicles: %d | %s",
                puente.sentido_actual == OESTE_ESTE ? "WEST→EAST (GREEN)" :
                (puente.sentido_actual == ESTE_OESTE ? "EAST→WEST (GREEN)" : "BOTH RED"),
                puente.vehiculos_en_puente,
                puente.ambulancia_esperando ? "PRIORITY AMBULANCE " : "");
    } else {
        sprintf(info_text,
                "CARNAGE MODE | Direction: %s | Vehicles: %d | %s",
                puente.sentido_actual == OESTE_ESTE ? "WEST→EAST" :
                (puente.sentido_actual == ESTE_OESTE ? "EAST→WEST" : "CLOSED"),
                puente.vehiculos_en_puente,
                puente.ambulancia_esperando ? "AMBULANCE WAITING " : "");
    }
    
    pthread_mutex_unlock(&puente.mutex_puente);
    
    gtk_label_set_text(GTK_LABEL(info_label), info_text);
    gtk_widget_queue_draw(drawing_area);
    return TRUE;
}

void* gui_update_thread(void* arg) {
    while(1) {
        gdk_threads_add_idle(update_info, NULL);
        usleep(100000);
    }
    return NULL;
}

void iniciar_gui() {
    gtk_init(NULL, NULL);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Bridge Simulator");
    gtk_window_set_default_size(GTK_WINDOW(window), 1400, 900);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Info label en la parte superior
    info_label = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(info_label), TRUE);
    gtk_widget_set_size_request(info_label, -1, 60);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 5);

    // Área de dibujo del puente
    drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing_area, -1, 600);
    g_signal_connect(drawing_area, "draw", G_CALLBACK(on_draw), NULL);
    gtk_box_pack_start(GTK_BOX(main_vbox), drawing_area, TRUE, TRUE, 0);

    // Panel de configuración inferior
    GtkWidget *config_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), config_hbox, FALSE, FALSE, 10);
    
    // Configuración OESTE (izquierda)
    GtkWidget *frame_west = gtk_frame_new("WEST CONFIGURATION");
    gtk_box_pack_start(GTK_BOX(config_hbox), frame_west, TRUE, TRUE, 5);
    config_label_west = gtk_label_new("");
    gtk_label_set_justify(GTK_LABEL(config_label_west), GTK_JUSTIFY_LEFT);
    gtk_container_add(GTK_CONTAINER(frame_west), config_label_west);
    
    // Configuración general (centro)
    GtkWidget *frame_general = gtk_frame_new("GENERAL CONFIGURATION");
    gtk_box_pack_start(GTK_BOX(config_hbox), frame_general, TRUE, TRUE, 5);
    general_config_label = gtk_label_new("");
    gtk_label_set_justify(GTK_LABEL(general_config_label), GTK_JUSTIFY_LEFT);
    gtk_container_add(GTK_CONTAINER(frame_general), general_config_label);
    
    // Configuración ESTE (derecha)
    GtkWidget *frame_east = gtk_frame_new("EAST CONFIGURATION");
    gtk_box_pack_start(GTK_BOX(config_hbox), frame_east, TRUE, TRUE, 5);
    config_label_east = gtk_label_new("");
    gtk_label_set_justify(GTK_LABEL(config_label_east), GTK_JUSTIFY_LEFT);
    gtk_container_add(GTK_CONTAINER(frame_east), config_label_east);
    
    // Inicializar labels con configuración
    actualizar_labels_configuracion();

    gtk_widget_show_all(window);

    pthread_t gui_thread;
    pthread_create(&gui_thread, NULL, gui_update_thread, NULL);
    pthread_detach(gui_thread);

    gtk_main();
}
