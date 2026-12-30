CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

gestionnaire: src/main.c src/lecture.c include/travail.h ; $(CC) $(CFLAGS) src/main.c src/lecture.c -o gestionnaire

clean: ; rm -f gestionnaire
