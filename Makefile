# Makefile — Práctica 4: API de Hilos (Pthreads)
# Compila los cuatro programas con las banderas del curso
# (-Wall -Wextra -std=c99) MÁS las que exige el enunciado:
#   -lm        para las funciones matemáticas del cálculo de pi
#   -lpthread  OBLIGATORIO para enlazar la API de hilos POSIX
# Se añade -D_POSIX_C_SOURCE=200809L para habilitar clock_gettime/CLOCK_MONOTONIC
# bajo -std=c99 (igual que en el laboratorio 3).

CC      := gcc
CFLAGS  := -Wall -Wextra -std=c99 -D_POSIX_C_SOURCE=200809L -O2
LDPI    := -lm
LDPAR   := -lpthread -lm
LDFIB   := -lpthread

.PHONY: all clean test bench

all: pi_s pi_p fibonacci fib_serial

# Versión serial de pi (el binario se llama pi_s, como en el enunciado).
pi_s: pi.c
	$(CC) $(CFLAGS) -o pi_s pi.c $(LDPI)

# Versión paralela de pi.
pi_p: pi_p.c
	$(CC) $(CFLAGS) -o pi_p pi_p.c $(LDPAR)

# Generador de Fibonacci con hilo trabajador.
fibonacci: fibonacci.c
	$(CC) $(CFLAGS) -o fibonacci fibonacci.c $(LDFIB)

# Fibonacci serial (apoyo para el análisis de tiempos).
fib_serial: fib_serial.c
	$(CC) $(CFLAGS) -o fib_serial fib_serial.c

# Banco de pruebas automatizado.
test: all
	bash test/test_lab4.sh

# Benchmark del cálculo de pi: genera la tabla de tiempos para el notebook.
bench: pi_s pi_p
	bash test/bench_pi.sh

clean:
	rm -f pi_s pi_p fibonacci fib_serial *.o
