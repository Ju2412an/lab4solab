/*
    pi_p.c — Práctica 4, Sección 1 (cálculo PARALELO de pi con Pthreads).

    Copia de pi.c paralelizada. Estrategia: PARALELISMO DE DATOS. El rango
    total de iteraciones [0, n-1] (los n rectángulos) se particiona entre
    T hilos; cada hilo calcula la suma parcial de su sub-rango en una
    variable LOCAL y la retorna al hilo principal vía pthread_join. El
    hilo main agrega las T sumas parciales y multiplica por fH para obtener
    pi. No se usan mutex dentro del bucle: cada hilo escribe solo en su
    propia estructura, asi que no hay contención ni condiciones de carrera.

    Decisiones de diseño:
    - Cada hilo recibe un puntero a su propia struct RangoHilo (paso de
      argumentos por referencia, como pidio el profesor). Allí guarda el
      resultado y devuelve &r->parcial vía pthread_exit/return, de modo que
      la suma parcial viaja de vuelta por el valor de retorno de pthread_join.
    - El reparto es por bloques contiguos (mejor localidad de caché). El
      ultimo hilo absorbe el residuo cuando n no es múltiplo de T.
    - Se mide EXCLUSIVAMENTE la region paralela (create + join), que es el
      equivalente a CalcPi: ese tiempo es Tp(N).

    Compilación (segun el enunciado):  gcc -o pi_p pi_p.c -lpthread -lm
    El flag -lpthread es OBLIGATORIO (el profesor insistió en la clase).
*/

#define _POSIX_C_SOURCE 200809L  /* clock_gettime/CLOCK_MONOTONIC con -std=c99 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

/* Argumento/resultado de cada hilo: rango asignado y su suma parcial. */
typedef struct {
    long   inicio;    /* primer índice del sub-rango (inclusive)   */
    long   fin;       /* último índice del sub-rango (exclusivo)    */
    double fH;        /* ancho del rectángulo (igual para todos)    */
    double parcial;   /* salida: suma parcial calculada por el hilo */
} RangoHilo;

/* Prototipos. */
double GetTime(void);
double f(double x);
void  *trabajador_pi(void *arg);
int    ejecutar(int argc, char *argv[]);

/*
    main — corto: delega en ejecutar().
*/
int main(int argc, char *argv[]) {
    return ejecutar(argc, argv);
}

/*
    GetTime — instante del reloj monotónico en segundos (ver pi.c).
*/
double GetTime(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double) t.tv_sec + (double) t.tv_nsec / 1.0e9;
}

/*
    f — integrando 4 / (1 + x^2). Idéntica a la de pi.c para comparar lo mismo.
*/
double f(double x) {
    return 4.0 / (1.0 + x * x);
}

/*
    trabajador_pi — función que ejecuta cada hilo. Recorre SOLO su sub-rango
    [inicio, fin), acumula en una variable local (sin mutex) y guarda el
    resultado en r->parcial. Devuelve un puntero a ese campo para que el
    hilo principal lo recoja mediante pthread_join (retorno por valor).
*/
void *trabajador_pi(void *arg) {
    RangoHilo *r = (RangoHilo *) arg;
    double suma = 0.0;   /* acumulador LOCAL: cada hilo tiene el suyo */
    long i;

    for (i = r->inicio; i < r->fin; i += 1) {
        double fX = r->fH * ((double) i + 0.5);
        suma += f(fX);
    }
    r->parcial = suma;
    return &r->parcial;  /* la suma parcial vuelve al main vía pthread_join */
}

/*
    ejecutar — lee n (rectángulos) y T (hilos) de la línea de comandos,
    crea los T hilos repartiendo el rango, sincroniza con pthread_join,
    agrega las sumas parciales y reporta pi y el tiempo paralelo Tp.
    Sigue el patrón reservar → verificar → usar → liberar → NULL.
*/
int ejecutar(int argc, char *argv[]) {
    long n = 2000000000L;  /* rectángulos por defecto (2e9, como el enunciado) */
    int  T = 1;            /* número de hilos por defecto                       */

    if (argc > 1) {
        n = strtol(argv[1], NULL, 10);
    }
    if (argc > 2) {
        T = (int) strtol(argv[2], NULL, 10);
    }
    if (n <= 0 || T <= 0) {
        fprintf(stderr, "Uso: %s [n_rectangulos>0] [n_hilos>0]\n", argv[0]);
        return 1;
    }

    const double fH = 1.0 / (double) n;

    /* Reservar: arreglos para los identificadores de hilo y sus argumentos. */
    pthread_t *hilos  = malloc((size_t) T * sizeof(pthread_t));
    RangoHilo *rangos = malloc((size_t) T * sizeof(RangoHilo));
    if (hilos == NULL || rangos == NULL) {
        perror("malloc");
        free(hilos);  hilos  = NULL;
        free(rangos); rangos = NULL;
        return 1;
    }

    /* Particion del rango [0, n) en T bloques contiguos casi iguales. */
    long base   = n / T;   /* tamaño base del lote por hilo */
    long resto  = n % T;   /* sobrante a repartir en los primeros hilos */
    long cursor = 0;

    double inicio = GetTime();   /* ---- inicio de la región paralela (Tp) ---- */

    for (int k = 0; k < T; k++) {
        long tam = base + (k < resto ? 1 : 0);  /* reparte el residuo */
        rangos[k].inicio  = cursor;
        rangos[k].fin     = cursor + tam;
        rangos[k].fH      = fH;
        rangos[k].parcial = 0.0;
        cursor += tam;

        if (pthread_create(&hilos[k], NULL, trabajador_pi, &rangos[k]) != 0) {
            perror("pthread_create");
            free(hilos);  hilos  = NULL;
            free(rangos); rangos = NULL;
            return 1;
        }
    }

    /* Sincronización: esperar a todos y agregar sus sumas parciales. */
    double fSum = 0.0;
    for (int k = 0; k < T; k++) {
        void *ret = NULL;
        if (pthread_join(hilos[k], &ret) != 0) {
            perror("pthread_join");
            free(hilos);  hilos  = NULL;
            free(rangos); rangos = NULL;
            return 1;
        }
        fSum += *(double *) ret;   /* recoge la suma parcial retornada */
    }

    double pi  = fH * fSum;        /* resultado final: área total */
    double fin = GetTime();        /* ---- fin de la región paralela (Tp) ---- */

    printf("pi  = %.15f\n", pi);
    printf("n   = %ld rectangulos, T = %d hilos\n", n, T);
    printf("Tp  = %.6f s  (tiempo paralelo, region create+join)\n", fin - inicio);

    /* Liberar y anular. */
    free(hilos);  hilos  = NULL;
    free(rangos); rangos = NULL;
    return 0;
}
