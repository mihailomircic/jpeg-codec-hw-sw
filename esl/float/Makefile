
CXX = g++

CXXFLAGS = -Wall -Wextra -g -std=c++17 -Isrc -DSC_INCLUDE_FX

# Linker opcije
LDFLAGS = -lsystemc -lm

# Direktorijumi
SRC_DIR = src
OBJ_DIR = obj

# Pronalazenje svih .cpp fajlova
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# Ime izvrsnog fajla
TARGET = compressor

# Default target
all: $(TARGET)

# Linkovanje
$(TARGET): $(OBJS)
	@echo "--- Linkujem $@ ---"
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

# Kompajliranje .cpp u .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: clean $(TARGET)
	@echo "=========================================="
	@echo "       POKRECEM SIMULACIJU (SystemC)      "
	@echo "=========================================="
	@if [ ! -f lena.bmp ]; then \
		echo "GRESKA: Nema fajla lena.bmp! Kopiraj sliku."; \
		exit 1; \
	fi
	@echo "[1/2] Kompresija: lena.bmp -> output.bin"
	./$(TARGET) -c lena.bmp output.bin
	@echo "------------------------------------------"
	@echo "[2/2] Dekompresija: output.bin -> rekonstrukcija.bmp"
	./$(TARGET) -d output.bin rekonstrukcija.bmp
	@echo "=========================================="
	@echo "GOTOVO!"

# Ciscenje
clean:
	@echo "--- Brisem stare fajlove ---"
	rm -rf $(OBJ_DIR) $(TARGET) output.bin rekonstrukcija.bmp

.PHONY: all clean run
