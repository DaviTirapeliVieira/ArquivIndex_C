CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -I include
FONTES = $(wildcard src/*.c)
CABECALHOS = $(wildcard include/*.h)

arquivindex: $(FONTES) $(CABECALHOS)
	$(CC) $(CFLAGS) -o arquivindex $(FONTES)

limpar:
	rm -f arquivindex arquivindex.exe