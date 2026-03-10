CC     = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude
LIBS   = -lbluetooth -lpthread
TARGET = geminus
OBJ    = obj/main.o obj/anuncio.o obj/relay.o obj/intercept.o

all: obj $(TARGET)

obj:
	mkdir -p obj

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LIBS)

obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj $(TARGET)
