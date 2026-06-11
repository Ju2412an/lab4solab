# Práctica No. 4: API de Hilos (POSIX Threads)

Laboratorio de Sistemas Operativos — Universidad de Antioquia — Ingeniería de Sistemas — 2026.
Curso: **[2554842] Sistemas Operativos y Laboratorios** — Profesor: **Johnny Alexander Aguirre Morales**.

Esta práctica aplica la API de Pthreads (`pthread_create`, `pthread_join`, `pthread_exit`) a dos
problemas: **(1)** la paralelización del cálculo de π por integración numérica, midiendo *Speedup* y
*Eficiencia*; y **(2)** un generador de la secuencia de Fibonacci con un hilo trabajador y memoria
compartida. El análisis cuantitativo está en el notebook [`analisis.ipynb`](analisis.ipynb).

---

# a) Integrantes

| Nombre completo | Correo institucional | Documento |
| :--- | :--- | :--- |
| Juan Pablo Cardona Aristizabal | juan.cardona59@udea.edu.co | 1.041.204.949 |
| Cristian Alberto Agudelo Marquez | cristian.agudelo1@udea.edu.co | 1.041.268.267 |

---

# Estructura del repositorio

```
lab 4/
├── 04-API-Hilos (1).pdf          # Enunciado oficial de la práctica
└── dev/
    ├── pi.c                      # Sección 1 — cálculo SERIAL de π        → binario pi_s
    ├── pi_p.c                    # Sección 1 — cálculo PARALELO de π       → binario pi_p
    ├── fibonacci.c               # Sección 2 — Fibonacci con hilo trabajador → binario fibonacci
    ├── fib_serial.c              # Sección 2 — Fibonacci serial (apoyo análisis) → binario fib_serial
    ├── Makefile                  # all / test / bench / clean
    ├── build_all.sh              # Compilación sin make
    ├── analisis.ipynb            # Notebook con tablas, gráficas y análisis (entregable h)
    ├── test/
    │   ├── test_lab4.sh          # 14 pruebas automatizadas
    │   └── bench_pi.sh           # Benchmark Ts / Tp para la gráfica de Speedup
    └── img/                      # Capturas de las pruebas
```

## Compilación y ejecución

```bash
cd "lab 4/dev"
make all          # compila pi_s, pi_p, fibonacci y fib_serial
make test         # corre las 14 pruebas automatizadas
make bench        # regenera la tabla de tiempos (lento: n = 2e9)
```

Las banderas usadas son las del curso más las que exige el enunciado:
`gcc -Wall -Wextra -std=c99 -D_POSIX_C_SOURCE=200809L -O2`, enlazando `-lpthread` (obligatorio para
la API de hilos) y `-lm` (funciones matemáticas del cálculo de π).
El binario serial de π se llama `pi_s` y el paralelo `pi_p`, tal como pide el PDF.

> **Nota sobre `-D_POSIX_C_SOURCE=200809L`:** bajo `-std=c99` estricto, `clock_gettime` y
> `CLOCK_MONOTONIC` no quedan visibles. La macro habilita la extensión POSIX.1-2008 sin renunciar al
> estándar C99 exigido por el profesor (mismo recurso que en el laboratorio 3).

---

# b) Documentación de todas las funciones

## `pi.c` — cálculo serial de π (binario `pi_s`)

| Función | Firma | Descripción |
| :--- | :--- | :--- |
| `main` | `int main(int argc, char *argv[])` | Punto de entrada corto; solo delega en `ejecutar()` (regla del curso: main no contiene lógica). |
| `GetTime` | `double GetTime(void)` | Devuelve el instante del reloj monotónico (`CLOCK_MONOTONIC`) en segundos con resolución de nanosegundos. Se usa `CLOCK_MONOTONIC` porque no se ve afectado por ajustes del reloj de pared (NTP, cambios de hora), lo que lo hace fiable para medir intervalos. |
| `f` | `double f(double x)` | Integrando `4 / (1 + x²)`. Se factoriza aparte para que `CalcPi` sea idéntica a la versión paralela y la comparación de rendimiento mida exactamente lo mismo en ambos programas. |
| `CalcPi` | `double CalcPi(long n)` | **Núcleo computacional** (lo que pide "terminar de implementar"). Recorre los `n` rectángulos, evalúa la altura `f(x)` en el punto medio de cada uno (`fH·(i+0.5)`), acumula la suma y la multiplica por el ancho `fH = 1/n` para obtener el área total (aproximación de π). |
| `ejecutar` | `int ejecutar(int argc, char *argv[])` | Lee `n` (número de rectángulos) de la línea de comandos, mide **exclusivamente** el tiempo de `CalcPi` con `GetTime()` e imprime π, `n` y el tiempo serial `Ts`. Valida que `n > 0`. |

## `pi_p.c` — cálculo paralelo de π (binario `pi_p`)

Estructura de datos: `RangoHilo` — argumento y resultado de cada hilo, con `inicio` (índice inicial
inclusivo), `fin` (índice final exclusivo), `fH` (ancho de rectángulo, igual para todos) y `parcial`
(salida: suma parcial calculada por ese hilo).

| Función | Firma | Descripción |
| :--- | :--- | :--- |
| `main` | `int main(int argc, char *argv[])` | Delega en `ejecutar()`. |
| `GetTime` | `double GetTime(void)` | Idéntica a la de `pi.c` (reloj monotónico en segundos). |
| `f` | `double f(double x)` | Integrando `4 / (1 + x²)`, idéntico a `pi.c` para comparar lo mismo. |
| `trabajador_pi` | `void *trabajador_pi(void *arg)` | Función que ejecuta **cada hilo**. Recorre **solo** su sub-rango `[inicio, fin)`, acumula en una variable **local** (sin mutex, por tanto sin contención ni condiciones de carrera) y guarda el resultado en `r->parcial`. Devuelve `&r->parcial` para que la suma viaje de vuelta al hilo principal vía el segundo argumento de `pthread_join`. |
| `ejecutar` | `int ejecutar(int argc, char *argv[])` | Lee `n` (rectángulos) y `T` (hilos), reserva los arreglos de `pthread_t` y `RangoHilo`, **particiona** `[0, n)` en `T` bloques contiguos (el residuo `n % T` se reparte uno a uno entre los primeros hilos), crea los `T` hilos con `pthread_create`, los sincroniza con `pthread_join`, **agrega** las `T` sumas parciales, multiplica por `fH` y reporta π y el tiempo paralelo `Tp`. Sigue el patrón reservar → verificar → usar → liberar → `NULL`. Mide exclusivamente la región `create + join`. |

## `fibonacci.c` — Fibonacci con hilo trabajador (binario `fibonacci`)

Estructura de datos: `ArgFib` — lo que `main` pasa **por referencia** al trabajador: `secuencia`
(puntero al arreglo compartido `unsigned long long *`) y `n` (cuántos términos generar).

| Función | Firma | Descripción |
| :--- | :--- | :--- |
| `main` | `int main(int argc, char *argv[])` | Delega en `ejecutar()`. |
| `trabajador_fib` | `void *trabajador_fib(void *arg)` | **Hilo esclavo.** Recibe (por referencia, vía `void *`) la struct con el puntero al arreglo compartido y `N`, y rellena el arreglo de forma **iterativa** con la recurrencia `F(n)=F(n-1)+F(n-2)` sembrada con `F(-2)=0` y `F(-1)=1`. El resultado viaja por el arreglo compartido, no por valor de retorno (retorna `NULL`). |
| `ejecutar` | `int ejecutar(int argc, char *argv[])` | Lee `N`, **reserva** con `malloc` el arreglo compartido (responsabilidad del hilo `main`), empaqueta el puntero y `N` en `ArgFib`, lanza **un único** hilo trabajador con `pthread_create`, se **bloquea** en `pthread_join` y solo entonces imprime la secuencia. Patrón reservar → verificar → usar → liberar → `NULL`. |

## `fib_serial.c` — Fibonacci serial, apoyo al análisis (binario `fib_serial`)

| Función | Firma | Descripción |
| :--- | :--- | :--- |
| `main` | `int main(int argc, char *argv[])` | Delega en `ejecutar()`. |
| `GetTime` | `double GetTime(void)` | Reloj monotónico en segundos (igual que en `pi.c`). |
| `ejecutar` | `int ejecutar(int argc, char *argv[])` | Reserva el arreglo, genera `N` términos iterativamente en el **hilo principal** (sin crear hilos), **mide el tiempo** de la generación y opcionalmente (`--print`) imprime la secuencia. Sirve para comparar contra `fibonacci.c` en la Sección 2 del análisis. |

---

# c) Problemas presentados y soluciones

## Problema 1 — `clock_gettime` no compilaba bajo `-std=c99`
Con `-std=c99` estricto el compilador no expone `clock_gettime` ni `CLOCK_MONOTONIC` (son extensiones
POSIX, no C estándar), y `GetTime()` no enlazaba.
**Solución:** definir `#define _POSIX_C_SOURCE 200809L` **antes** de los `#include` en los cuatro
fuentes, y añadir `-D_POSIX_C_SOURCE=200809L` al `Makefile`. Habilita POSIX.1-2008 sin abandonar C99.

## Problema 2 — ¿Cómo retornar la suma parcial de cada hilo sin mutex?
El enunciado prohíbe explícitamente usar mutex dentro del bucle (introduciría alta contención).
**Solución:** cada hilo acumula en una **variable local** y deja el resultado en su propio campo
`r->parcial` (cada hilo escribe en una struct distinta → sin condiciones de carrera). Devuelve
`&r->parcial`; el `main` lo recoge con el segundo parámetro de `pthread_join`. Así la suma parcial
"viaja" de vuelta por el valor de retorno del hilo, como sugiere el PDF.

## Problema 3 — Reparto del rango cuando `n` no es múltiplo de `T`
Si se asignan bloques de tamaño `n/T`, los últimos `n % T` rectángulos quedan sin procesar y π sale mal.
**Solución:** `base = n/T`, `resto = n%T`; los primeros `resto` hilos reciben un rectángulo extra
(`tam = base + (k < resto ? 1 : 0)`). Así se cubre el rango completo `[0, n)` con bloques contiguos
(buena localidad de caché). La prueba 7 valida `n = 1 000 000` con `T = 7` (no divisible).

## Problema 4 — Overflow de `unsigned long long` en Fibonacci
A partir de `F(91)` los términos superan los 64 bits y "envuelven" (wrap-around), volviéndose
numéricamente incorrectos.
**Solución / decisión:** se usa `unsigned long long` (el mayor exacto es `F(90) = 12 200 160 415 121 876 738`)
y se documenta la limitación. Es irrelevante para el objetivo del ejercicio —medir el **costo de generar
N términos**, que es O(N) independientemente del valor— y para N grande (100k+) lo que importa es el tiempo,
no el valor numérico.

## Problema 5 — Interpretación de la recurrencia `F(-2)=0, F(-1)=1`
La recurrencia del PDF, sembrada con `F(-2)=0` y `F(-1)=1`, produce `arreglo[0]=F(0)=1`,
`arreglo[1]=F(1)=2`, `arreglo[2]=3, 5, 8, 13...` — es la sucesión clásica **desplazada dos posiciones**,
no la habitual `0 1 1 2 3...`.
**Solución:** se sigue **literalmente** la definición del enunciado. Por eso `./fibonacci 10` imprime
`1 2 3 5 8 13 21 34 55 89` y `./fibonacci 15` termina en `987`. Documentado para que no parezca un error.

## Problema 6 — Medir "solo CalcPi" y no la E/S ni el arranque del proceso
El enunciado pide medir **exclusivamente** el núcleo computacional.
**Solución:** las llamadas a `GetTime()` envuelven únicamente `CalcPi` en el serial, y únicamente la
**región `pthread_create … pthread_join`** en el paralelo (que es el equivalente exacto de `CalcPi`).
La reserva de `malloc`, el parseo de argumentos y los `printf` quedan **fuera** de la medición.

## Problema 7 — Fluctuación de tiempos bajo WSL
Una sola corrida de `pi_p` daba tiempos ruidosos (el scheduler de WSL/Windows interfiere).
**Solución:** `bench_pi.sh` ejecuta cada configuración `REPS=3` veces y se queda con el **mínimo**
(la corrida menos contaminada por el planificador), que es la práctica estándar para microbenchmarks.

---

# d) Pruebas realizadas

## d.1 Banco automatizado — `test/test_lab4.sh` (14/14 PASA)

Ejecutado en Ubuntu 24 sobre WSL con `bash test/test_lab4.sh` (o `make test`). Última corrida:
**TODAS PASARON: 14/14**.

| # | Programa | Caso | Verifica |
| :-: | :--- | :--- | :--- |
| 1 | `pi_s` | `./pi_s 1000000` | Aproxima `pi = 3.14159…` (serial correcto) |
| 2 | `pi_s` | salida | Reporta la línea `Ts =` |
| 3 | `pi_s` | `./pi_s 0` | Rechaza `n = 0` con exit 1 |
| 4 | `pi_p` | `./pi_p 1000000 1` | Aproxima π con `T = 1` |
| 5 | `pi_p` | `./pi_p 1000000 4` | Aproxima π con `T = 4` |
| 6 | `pi_p` | salida | Reporta la línea `Tp =` |
| 7 | `pi_p` | `./pi_p 1000000 7` | Partición con residuo (`n` no múltiplo de `T`) sigue dando π |
| 8 | `pi_p` | `./pi_p 1000 0` | Rechaza `T = 0` con exit 1 |
| 9 | `fibonacci` | `./fibonacci 10` | Salida exacta `1 2 3 5 8 13 21 34 55 89` |
| 10 | `fibonacci` | `./fibonacci 15` | Termina en `… 610 987` |
| 11 | `fibonacci` | `./fibonacci 1` | Caso mínimo `= 1` |
| 12 | `fibonacci` | `./fibonacci 0` | Rechaza `N = 0` con exit 1 |
| 13 | `fib_serial` | `./fib_serial 100000` | Reporta tiempo para N grande (análisis) |
| 14 | `fib_serial` | `./fib_serial 5 --print` | Salida exacta `1 2 3 5 8` |

Captura de la corrida completa (`make clean && make all && make test`):

![Banco de pruebas: 14/14 PASA](img/01-test-suite-14de14.jpeg)

## d.2 Verificación funcional de la salida

### π serial — `./pi_s 500000000`

![pi serial](img/02-pi-serial.jpeg)

```text
pi  = 3.141592653589814
n   = 500000000 rectangulos
Ts  = 1.123783 s  (tiempo de CalcPi, serial)
```

### π paralelo, 1 hilo — `./pi_p 500000000 1`

![pi paralelo con 1 hilo](img/03-pi-paralelo-1hilo.jpeg)

```text
pi  = 3.141592653589814
n   = 500000000 rectangulos, T = 1 hilos
Tp  = 0.981025 s  (tiempo paralelo, region create+join)
```

Con un solo hilo el tiempo es prácticamente igual al serial: el overhead de crear un hilo y hacer
`pthread_join` es despreciable.

### π paralelo, 6 hilos — `./pi_p 500000000 6`

![pi paralelo con 6 hilos](img/04-pi-paralelo-6hilos.jpeg)

```text
pi  = 3.141592653589641
n   = 500000000 rectangulos, T = 6 hilos
Tp  = 0.318635 s  (tiempo paralelo, region create+join)
```

Con 6 hilos (los núcleos físicos de la máquina) el tiempo cae de `1.12 s` a `0.32 s` (Speedup ≈ 3.5×
respecto al serial), produciendo **la misma** aproximación de π. Esto confirma que la partición del
rango y la agregación de sumas parciales son correctas para cualquier `T`.

### Fibonacci con hilo trabajador — `./fibonacci 15`

![fibonacci 15](img/05-fibonacci.jpeg)

```text
1 2 3 5 8 13 21 34 55 89 144 233 377 610 987
```

Salida exacta que pide el enunciado (sucesión desplazada dos posiciones, ver Problema 5).

### Fibonacci serial para análisis — `./fib_serial 100000`

![fib_serial 100000](img/06-fib-serial.jpeg)

```text
N      = 100000 terminos (serial, sin hilos)
Tiempo = 0.000660 s  (generacion iterativa)
```

Versión sin hilos usada en el notebook para mostrar que la generación es O(N).

## d.3 Benchmark de rendimiento (`test/bench_pi.sh`, n = 2×10⁹, máquina de 6 núcleos)

Datos que alimentan el notebook (mejor de 3 corridas):

| N (Hilos) | Tp (s) | Speedup (Ts/Tp) | Eficiencia (Speedup/N) |
| :-: | :-: | :-: | :-: |
| 1 | 2.556211 | 1.020 | 1.020 |
| 2 | 1.305586 | 1.996 | 0.998 |
| 4 | 0.672785 | 3.874 | 0.969 |
| 6 | 0.517332 | 5.038 | 0.840 |
| 8 | 0.524879 | 4.966 | 0.621 |
| 12 | 0.467657 | 5.573 | 0.464 |
| 16 | 0.938859 | 2.776 | 0.174 |

Con `Ts = 2.606529 s`. El análisis completo (gráfica de Speedup/Eficiencia y discusión) está en
[`analisis.ipynb`](analisis.ipynb).

---

# e) Video de sustentación (10 minutos)

🔗 **Enlace:** https://drive.google.com/file/d/16jDp3jRMhQfH6C9e-ktIJLwYJ2WCTHQA/view?usp=sharing

El video cubre los cuatro puntos exigidos por el enunciado: estrategia de paralelización en `pi_p.c`,
paso del arreglo compartido y sincronización en `fibonacci.c`, demostración en vivo (`pi_s`, `pi_p`
con 1 y N hilos, `fibonacci`) y explicación de la gráfica de Speedup.

---

# f) Manifiesto de transparencia (uso de IA generativa)

Durante el desarrollo de esta práctica se utilizó una IA generativa (asistente de Claude) como copiloto en los siguientes puntos concretos:

- **Estructuración del README.md**: se solicitó una propuesta de organización con las siete secciones obligatorias del enunciado y se ajustó manualmente el contenido de cada apartado tras revisarlo.
- **Discusión de la estrategia de paralelización:** repartir el rango por bloques contiguos, evitar
  mutex acumulando en variable local y retornar la suma parcial vía `pthread_join`.
- **Apoyo en el análisis** (fórmulas de Speedup/Eficiencia, lectura de la curva, redacción del notebook).

---

# g) Conclusiones

1. **El paralelismo de datos escala bien hasta el número de núcleos físicos.** Con 6 núcleos, el
   Speedup crece casi linealmente hasta `T = 6` (Speedup ≈ 5.0, eficiencia ≈ 0.84) y el `CalcPi`
   paralelo es la prueba directa de que repartir un bucle independiente entre hilos reduce el tiempo
   de pared de forma proporcional a los recursos disponibles.

2. **El overhead de hilos es despreciable cuando el trabajo es grande.** `Tp(1) = 2.556 s` es
   prácticamente igual a `Ts = 2.607 s` (Speedup ≈ 1.02): crear un hilo, una struct y un `pthread_join`
   cuesta microsegundos, insignificantes frente a ~2.6 s de cómputo con `n = 2×10⁹`.

3. **Más hilos que núcleos degrada el rendimiento.** A partir de `T = 8` la eficiencia cae con fuerza
   (0.62 → 0.46 → 0.17) y en `T = 16` el tiempo empeora: el oversubscription obliga al planificador a
   multiplexar hilos sobre los mismos núcleos, añadiendo cambios de contexto y competencia por la
   caché sin trabajo útil adicional. El punto óptimo coincide con el número de núcleos físicos.

4. **Evitar mutex en el bucle fue clave para el Speedup.** Al acumular cada hilo en una variable local
   y agregar solo al final (en `main`, tras `pthread_join`), no hay contención en la región caliente.
   Un mutex por iteración habría serializado el bucle y anulado la ganancia del paralelismo.

5. **Un solo hilo trabajador NO acelera un cómputo inherentemente secuencial.** En Fibonacci cada
   término depende de los dos anteriores, así que la generación es O(N) y secuencial: el hilo
   trabajador no aporta *speedup* (no hay nada que paralelizar), su valor es de **organización** —
   descargar el trabajo del hilo principal—. Esto contrasta con π, cuyo bucle sí es paralelizable
   porque cada iteración es independiente.

6. **`pthread_join` es la garantía de seguridad sobre la memoria compartida.** En Fibonacci, `main`
   reserva el arreglo y se bloquea en `pthread_join`; solo cuando el trabajador confirma su
   terminación `main` lee el arreglo. Sin esa barrera de sincronización habría una condición de
   carrera entre la escritura del trabajador y la lectura del principal.

7. **Medir "lo correcto" cambia las conclusiones.** Instrumentar exclusivamente la región paralela
   (`create + join`), repetir las corridas y quedarse con el mínimo fue necesario para obtener curvas
   limpias bajo WSL; medir el proceso completo o una sola corrida habría enmascarado el verdadero
   comportamiento del paralelismo.

---

# h) Notebook de análisis

El análisis cuantitativo completo —tablas de Speedup/Eficiencia, gráfica de líneas, curva log-log de
Fibonacci serial y la discusión escrita de ambas secciones— está en
[`analisis.ipynb`](analisis.ipynb), tal como exige el enunciado.
