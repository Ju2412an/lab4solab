/*
    pi.c — Práctica 4, Sección 1 (cálculo SERIAL de pi).

    Aproxima pi mediante integración numérica (regla del punto medio):

        integral_0^1  4 / (1 + x^2) dx  =  pi

    El intervalo [0, 1] se divide en n rectángulos; se suma el área de
    todos y el resultado es la aproximación de pi. Este es el "núcleo
    computacional" que en la versión paralela (pi_p.c) se reparte entre
    varios hilos. Aquí lo ejecuta un único hilo (programación clásica).

    El profesor pidió completar la función CalcPi y medir EXCLUSIVAMENTE
    su tiempo de ejecucion con una funcion tipo GetTime() basada en
    clock_gettime(CLOCK_MONOTONIC, ...), tal como mostro en la clase del
    11 de mayo. Ese tiempo es el Ts (tiempo serial) del análisis.

    Compilación (segun el enunciado):  gcc -o pi_s pi.c -lm
*/

#define _POSIX_C_SOURCE 200809L  /* habilita clock_gettime/CLOCK_MONOTONIC con -std=c99 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Prototipos: declarados arriba, cuerpo abajo (regla del curso). */
double GetTime(void);
double f(double x);
double CalcPi(long n);
int    ejecutar(int argc, char *argv[]);

/*
    main — corto: solo delega en ejecutar() para mantener la lógica
    fuera del punto de entrada (regla del curso).
*/
int main(int argc, char *argv[]) {
    return ejecutar(argc, argv);
}

/*
    GetTime — devuelve el instante actual del reloj monotónico en
    segundos (con resolución de nanosegundos). Se usa CLOCK_MONOTONIC
    porque no se ve afectado por ajustes del reloj de pared (NTP, cambios
    de hora), lo que lo hace fiable para medir intervalos de duración.
*/
double GetTime(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double) t.tv_sec + (double) t.tv_nsec / 1.0e9;
}

/*
    f — integrando 4 / (1 + x^2). Se factoriza en su propia función para
    que CalcPi quede idéntica a la versión paralela y la comparación de
    rendimiento mida lo mismo en ambos programas.
*/
double f(double x) {
    return 4.0 / (1.0 + x * x);
}

/*
    CalcPi — núcleo computacional. Recorre los n rectángulos, evalúa la
    altura f(x) en el punto medio de cada uno y acumula la suma. Multiplica
    al final por el ancho fH para obtener el área total (aproximación de pi).
    Esta es la función que el enunciado pide "terminar de implementar".
*/
double CalcPi(long n) {
    const double fH = 1.0 / (double) n;  /* ancho de cada rectángulo */
    double fSum = 0.0;
    double fX;
    long i;

    for (i = 0; i < n; i += 1) {
        fX    = fH * ((double) i + 0.5);  /* punto medio del rectángulo i */
        fSum += f(fX);
    }
    return fH * fSum;
}

/*
    ejecutar — lee n de la línea de comandos (cuántos rectángulos), mide
    solo el tiempo de CalcPi e imprime la aproximación junto con el tiempo
    serial Ts. Verifica el argumento antes de usarlo.
*/
int ejecutar(int argc, char *argv[]) {
    long n = 2000000000L;  /* valor por defecto sugerido en el enunciado (2e9) */

    if (argc > 1) {
        n = strtol(argv[1], NULL, 10);
        if (n <= 0) {
            fprintf(stderr, "Uso: %s [n_rectangulos > 0]\n", argv[0]);
            return 1;
        }
    }

    double inicio = GetTime();
    double pi     = CalcPi(n);
    double fin    = GetTime();

    printf("pi  = %.15f\n", pi);
    printf("n   = %ld rectangulos\n", n);
    printf("Ts  = %.6f s  (tiempo de CalcPi, serial)\n", fin - inicio);
    return 0;
}
