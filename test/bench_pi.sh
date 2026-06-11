#!/usr/bin/env bash
# bench_pi.sh — Mide Ts (serial) y Tp(N) (paralelo) del cálculo de pi
# para alimentar la tabla y la gráfica de Speedup del notebook analisis.ipynb.
# Ejecuta cada configuración REPS veces y se queda con el MEJOR tiempo (mínimo),
# que es el menos contaminado por el scheduler del sistema/WSL.
#
# Uso:  bash test/bench_pi.sh [N_RECTANGULOS] [REPS]
# Salida: líneas "T <hilos> <mejor_tiempo>" + "S 0 <mejor_Ts>", fáciles de parsear.
set -u
cd "$(dirname "$0")/.."

N="${1:-2000000000}"     # 2e9 rectángulos, como pide el enunciado
REPS="${2:-3}"
HILOS=(1 2 4 6 8 12 16)  # 1..2x nucleos (la maquina de prueba tiene 6 nucleos)

mejor_tiempo() {  # $1=comando que imprime una linea "...= <t> s"; corre REPS veces
    local best=""
    for ((r = 0; r < REPS; r++)); do
        local out t
        out=$("$@")
        # Toma solo la línea del tiempo (Ts/Tp) y extrae el número antes de " s".
        t=$(echo "$out" | grep -E '^T[sp]' | grep -oE '[0-9]+\.[0-9]+' | head -1)
        if [ -z "$best" ] || awk "BEGIN{exit !($t < $best)}"; then best="$t"; fi
    done
    echo "$best"
}

echo "# benchmark pi  N=$N  REPS=$REPS  ($(date))"
echo "# nucleos: $(nproc)"

ts=$(mejor_tiempo ./pi_s "$N")
echo "S 0 $ts"

for h in "${HILOS[@]}"; do
    tp=$(mejor_tiempo ./pi_p "$N" "$h")
    echo "T $h $tp"
done
