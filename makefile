CC = gcc
CFLAGS = -Wall -pthread -Iinclude `pkg-config --cflags gtk+-3.0`
LDFLAGS = -lm -pthread `pkg-config --libs gtk+-3.0`

# Directorios
SRC_DIR = src
OBJ_DIR = obj
INC_DIR = include

# Archivos
TARGET = bridge
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

# Regla principal
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS) $(LDFLAGS)

# Regla para compilar archivos .c a .o en obj/
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Crear directorio obj si no existe
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Reglas específicas para dependencias (opcional pero recomendado)
$(OBJ_DIR)/main.o: $(SRC_DIR)/main.c $(INC_DIR)/config.h $(INC_DIR)/puente.h $(INC_DIR)/vehiculo.h $(INC_DIR)/cola.h
$(OBJ_DIR)/puente.o: $(SRC_DIR)/puente.c $(INC_DIR)/puente.h $(INC_DIR)/config.h $(INC_DIR)/cola.h
$(OBJ_DIR)/vehiculo.o: $(SRC_DIR)/vehiculo.c $(INC_DIR)/vehiculo.h $(INC_DIR)/config.h $(INC_DIR)/puente.h $(INC_DIR)/cola.h
$(OBJ_DIR)/cola.o: $(SRC_DIR)/cola.c $(INC_DIR)/cola.h $(INC_DIR)/config.h
$(OBJ_DIR)/config.o: $(SRC_DIR)/config.c $(INC_DIR)/config.h
$(OBJ_DIR)/gui.o: $(SRC_DIR)/gui.c $(INC_DIR)/config.h $(INC_DIR)/puente.h $(INC_DIR)/cola.h
$(OBJ_DIR)/semaforo.o: $(SRC_DIR)/semaforo.c $(INC_DIR)/semaforo.h $(INC_DIR)/puente.h $(INC_DIR)/cola.h
$(OBJ_DIR)/oficial.o: $(SRC_DIR)/oficial.c $(INC_DIR)/oficial.h $(INC_DIR)/puente.h $(INC_DIR)/cola.h

# Limpiar
clean:
	rm -f $(TARGET) $(OBJ_DIR)/*.o

# Limpiar todo (incluyendo el ejecutable)
clean-all: clean
	rm -rf $(OBJ_DIR)

# Ejecutar
run: $(TARGET)
	./$(TARGET)

# Mostrar ayuda
help:
	@echo "Comandos disponibles:"
	@echo "  make        - Compilar el programa"
	@echo "  make clean  - Limpiar archivos objeto"
	@echo "  make clean-all - Limpiar todo (incluye obj/)"
	@echo "  make run    - Compilar y ejecutar"
	@echo "  make help   - Mostrar esta ayuda"

.PHONY: all clean clean-all run help