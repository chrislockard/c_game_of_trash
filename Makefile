CC     = gcc
CFLAGS = -Wall -Wextra -Wpedantic -Oz -Iinclude
SRC    = main.c src/card.c
OUT    = trash

$(OUT): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

clean:
	rm -rf $(OUT)
