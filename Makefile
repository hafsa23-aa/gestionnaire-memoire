CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude
SRC = src/main.c src/lecture.c src/ordonnanceur.c src/memoire.c

gestionnaire: $(SRC) include/travail.h ; $(CC) $(CFLAGS) $(SRC) -o gestionnaire

clean: ; rm -f gestionnaire
test: gestionnaire ; bash tests/test.sh
