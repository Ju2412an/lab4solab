#!/usr/bin/env bash
# Build helper para compilar los cuatro programas de la práctica 4
# directamente con gcc cuando `make` no está instalado.
set -e
cd "$(dirname "$0")"

CFLAGS="-Wall -Wextra -std=c99 -D_POSIX_C_SOURCE=200809L -O2"

echo "==> pi_s (serial)"
gcc $CFLAGS -o pi_s        pi.c         -lm
echo "==> pi_p (paralelo)"
gcc $CFLAGS -o pi_p        pi_p.c       -lpthread -lm
echo "==> fibonacci (hilo trabajador)"
gcc $CFLAGS -o fibonacci   fibonacci.c  -lpthread
echo "==> fib_serial (serial)"
gcc $CFLAGS -o fib_serial  fib_serial.c

echo "OK: 4 binarios compilados (pi_s, pi_p, fibonacci, fib_serial)"
