/*
    fib_serial.c — Práctica 4, apoyo para el ANÁLISIS de la Sección 2.

    El notebook pide "implementar el cálculo de la serie de Fibonacci SIN el
    uso de hilos y probarlo (en tiempo) para N grande (más de 100e3 valores)".
    Este programa genera la secuencia de forma ITERATIVA en el hilo principal
    (sin crear hilos trabajadores) y mide el tiempo de generación, para
    compararlo contra fibonacci.c (versión con hilo trabajador).

    Observación clave: la generación de la secuencia es O(N) tanto serial como
    "con hilo", y además es INHERENTEMENTE SECUENCIAL (cada término depende de
    los dos anteriores), por lo que un único hilo trabajador NO acelera el
    cálculo: su valor es de organización/responsividad (descargar el trabajo
    del hilo principal), no de speedup. Esto se discute en el README/notebook.

    Nota sobre recursión: calcular cada F(i) con la recursión ingenua
    (dos llamadas por término) es exponencial — O(phi^N) — e inviable para
    N>40. Por eso, igual que en fibonacci.c, se genera iterativamente.

    Compilación:  gcc -o fib_serial fib_serial.c
    Uso:          ./fib_serial [N] [--print]
*/

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Prototipos. */
double GetTime(void);
int    ejecutar(int argc, char *argv[]);

/*
    main — corto: delega en ejecutar().
*/
int main(int argc, char *argv[]) {
    return ejecutar(argc, argv);
}

/*
    GetTime — instante del reloj monotónico en segundos.
*/
double GetTime(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double) t.tv_sec + (double) t.tv_nsec / 1.0e9;
}

/*
    ejecutar — reserva el arreglo, genera N términos iterativamente midiendo
    el tiempo y (opcionalmente, con --print) imprime la secuencia. Mismo patrón
    de memoria que el resto de la práctica.
*/
int ejecutar(int argc, char *argv[]) {
    long n = 100000;       /* > 100e3 por defecto, como pide el análisis */
    int  imprimir = 0;

    if (argc > 1) {
        n = strtol(argv[1], NULL, 10);
        if (n <= 0) {
            fprintf(stderr, "Uso: %s [N>0] [--print]\n", argv[0]);
            return 1;
        }
    }
    if (argc > 2 && strcmp(argv[2], "--print") == 0) {
        imprimir = 1;
    }

    unsigned long long *secuencia = malloc((size_t) n * sizeof(unsigned long long));
    if (secuencia == NULL) {
        perror("malloc secuencia");
        return 1;
    }

    unsigned long long prev2 = 0;  /* F(-2) */
    unsigned long long prev1 = 1;  /* F(-1) */

    double inicio = GetTime();
    for (long i = 0; i < n; i++) {
        unsigned long long actual = prev1 + prev2;
        secuencia[i] = actual;
        prev2 = prev1;
        prev1 = actual;
    }
    double fin = GetTime();

    if (imprimir) {
        for (long i = 0; i < n; i++) {
            printf("%llu", secuencia[i]);
            printf(i + 1 < n ? " " : "\n");
        }
    }

    printf("N       = %ld terminos (serial, sin hilos)\n", n);
    printf("Tiempo  = %.6f s  (generacion iterativa)\n", fin - inicio);

    free(secuencia);
    secuencia = NULL;
    return 0;
}
