CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -Isrc
LDFLAGS = -lm

SRCS = src/vtk.c src/modulo_a.c src/modulo_b.c src/modulo_c.c src/modulo_d.c

all: cco_explorer

cco_explorer: $(SRCS) src/main.c src/vtk.h src/modulos.h
	$(CC) $(CFLAGS) $(SRCS) src/main.c -o cco_explorer $(LDFLAGS)

test_cco_explorer: $(SRCS) tests/test_cco_explorer.c src/vtk.h src/modulos.h
	$(CC) $(CFLAGS) $(SRCS) tests/test_cco_explorer.c -o test_cco_explorer $(LDFLAGS)

run: cco_explorer
	./cco_explorer --entrada dados_modelos3D --todos --saida resultados

test: test_cco_explorer
	mkdir -p resultados
	./test_cco_explorer dados_modelos3D | tee resultados/testes_aceitacao.txt

clean:
	rm -f cco_explorer test_cco_explorer

.PHONY: all run test clean
