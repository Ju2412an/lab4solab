/*
    fibonacci.c — Práctica 4, Sección 2 (generador de Fibonacci con UN hilo
    trabajador y memoria compartida).

    Modelo maestro–esclavo con dos hilos:
      - El hilo MAIN (maestro) reserva con malloc un arreglo compartido de
        tamaño N, lanza UN único hilo trabajador pasándole por referencia el
        puntero al arreglo y el valor de N (dentro de una struct), y se
        BLOQUEA en pthread_join.
      - El hilo TRABAJADOR (esclavo) calcula los N términos de la secuencia
        y los almacena secuencialmente en el arreglo compartido.
      - Tras pthread_join, garantizado que el trabajador terminó, main
        imprime la secuencia.

    Definición de la secuencia (tal como la da el enunciado):
        F(-2) = 0,  F(-1) = 1,  F(n) = F(n-1) + F(n-2)  para n >= 0
    => arreglo[0]=F(0)=1, arreglo[1]=F(1)=2, arreglo[2]=3, 5, 8, 13, ...
    Es la sucesión de Fibonacci clásica desplazada dos posiciones; se sigue
    LITERALMENTE la recurrencia del PDF (ver README, decisión de diseño).

    Se usa unsigned long long. A partir de F(91) los valores desbordan 64
    bits y se vuelven incorrectos numéricamente; esto es irrelevante para
    el objetivo del ejercicio (medir el costo de generar N términos) y queda
    documentado como limitación en el README.

    Compilación (segun el enunciado):  gcc -o fibonacci fibonacci.c -lpthread
    Verificacion:                       ./fibonacci 10
*/

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/* Datos que el main pasa POR REFERENCIA al hilo trabajador. */
typedef struct {
    unsigned long long *secuencia;  /* puntero al arreglo compartido */
    long                n;          /* cuántos términos generar      */
} ArgFib;

/* Prototipos. */
void *trabajador_fib(void *arg);
int   ejecutar(int argc, char *argv[]);

/*
    main — corto: delega en ejecutar().
*/
int main(int argc, char *argv[]) {
    return ejecutar(argc, argv);
}

/*
    trabajador_fib — hilo esclavo. Recibe (por referencia, vía void*) la
    struct con el puntero al arreglo compartido y N, y rellena el arreglo
    de forma iterativa con la recurrencia F(n)=F(n-1)+F(n-2), sembrada con
    F(-2)=0 y F(-1)=1. Iterativo (no recursión exponencial) para que generar
    N términos cueste O(N).
*/
void *trabajador_fib(void *arg) {
    ArgFib *a = (ArgFib *) arg;
    unsigned long long prev2 = 0;  /* F(-2) */
    unsigned long long prev1 = 1;  /* F(-1) */
    long i;

    for (i = 0; i < a->n; i++) {
        unsigned long long actual = prev1 + prev2;  /* F(i) */
        a->secuencia[i] = actual;
        prev2 = prev1;
        prev1 = actual;
    }
    return NULL;  /* el resultado viaja por el arreglo compartido, no por retorno */
}

/*
    ejecutar — lee N de la línea de comandos, reserva el arreglo compartido,
    lanza el hilo trabajador, espera con pthread_join e imprime la secuencia.
    Patrón reservar → verificar → usar → liberar → NULL.
*/
int ejecutar(int argc, char *argv[]) {
    long n = 10;  /* por defecto imprime los primeros 10 (verificación del PDF) */

    if (argc > 1) {
        n = strtol(argv[1], NULL, 10);
        if (n <= 0) {
            fprintf(stderr, "Uso: %s [N > 0]\n", argv[0]);
            return 1;
        }
    }

    /* Reservar el arreglo compartido (responsabilidad del hilo main). */
    unsigned long long *secuencia = malloc((size_t) n * sizeof(unsigned long long));
    if (secuencia == NULL) {
        perror("malloc secuencia");
        return 1;
    }

    /* Empaquetar los datos que recibirá el trabajador por referencia. */
    ArgFib arg;
    arg.secuencia = secuencia;
    arg.n         = n;

    pthread_t trabajador;
    if (pthread_create(&trabajador, NULL, trabajador_fib, &arg) != 0) {
        perror("pthread_create");
        free(secuencia);
        secuencia = NULL;
        return 1;
    }

    /* Sincronización: main NO accede al arreglo hasta que el trabajador acaba. */
    if (pthread_join(trabajador, NULL) != 0) {
        perror("pthread_join");
        free(secuencia);
        secuencia = NULL;
        return 1;
    }

    /* Ya es seguro leer los resultados generados por el trabajador. */
    for (long i = 0; i < n; i++) {
        printf("%llu", secuencia[i]);
        printf(i + 1 < n ? " " : "\n");
    }

    free(secuencia);
    secuencia = NULL;
    return 0;
}
