#!/usr/bin/env bash
# test_lab4.sh — Pruebas automatizadas para la práctica 4 (API de Hilos).
# Ejecutar desde dev/ con `bash test/test_lab4.sh` o `make test`.
# Compila (si hace falta) y verifica la funcionalidad de los cuatro programas.
set -u
cd "$(dirname "$0")/.."

PASS=0
FAIL=0
FAILED_TESTS=()

verde() { printf "\033[0;32m%s\033[0m" "$1"; }
rojo()  { printf "\033[0;31m%s\033[0m" "$1"; }

# check_grep <nombre> <archivo> <patron>  -> el patron DEBE aparecer
check_grep() {
    local nombre="$1" archivo="$2" patron="$3"
    if grep -qE "$patron" "$archivo"; then
        echo "  $(verde 'PASS')  $nombre"; PASS=$((PASS + 1))
    else
        echo "  $(rojo 'FAIL')  $nombre"
        echo "         patron esperado: $patron"
        FAIL=$((FAIL + 1)); FAILED_TESTS+=("$nombre")
    fi
}

# check_exit <nombre> <esperado> <real>
check_exit() {
    local nombre="$1" esp="$2" real="$3"
    if [ "$esp" = "$real" ]; then
        echo "  $(verde 'PASS')  $nombre"; PASS=$((PASS + 1))
    else
        echo "  $(rojo 'FAIL')  $nombre (exit esperado=$esp, real=$real)"
        FAIL=$((FAIL + 1)); FAILED_TESTS+=("$nombre")
    fi
}

echo ">>> Compilando todos los binarios..."
if command -v make >/dev/null 2>&1; then
    make all >/dev/null 2>&1 || { echo "$(rojo 'ERROR'): make all falló"; exit 2; }
else
    bash build_all.sh >/dev/null 2>&1 || { echo "$(rojo 'ERROR'): build_all.sh falló"; exit 2; }
fi

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# ------------------------------------------------------------------ pi serial
echo ""
echo "=== 1. pi.c — cálculo serial ==="
./pi_s 1000000 > "$TMP/pis.out"
check_grep "1 pi_s aproxima pi=3.14159" "$TMP/pis.out" "pi  = 3\.14159"
check_grep "2 pi_s reporta Ts"          "$TMP/pis.out" "Ts  ="
./pi_s 0 2>"$TMP/pis_err.out"; check_exit "3 pi_s rechaza n=0" 1 $?

# ------------------------------------------------------------------ pi paralelo
echo ""
echo "=== 2. pi_p.c — cálculo paralelo ==="
./pi_p 1000000 1 > "$TMP/pp1.out"
check_grep "4 pi_p T=1 aproxima pi"   "$TMP/pp1.out" "pi  = 3\.14159"
./pi_p 1000000 4 > "$TMP/pp4.out"
check_grep "5 pi_p T=4 aproxima pi"   "$TMP/pp4.out" "pi  = 3\.14159"
check_grep "6 pi_p reporta Tp"        "$TMP/pp4.out" "Tp  ="
# n NO múltiplo de T: la partición con residuo debe seguir dando pi.
./pi_p 1000000 7 > "$TMP/pp7.out"
check_grep "7 pi_p n no-multiplo de T" "$TMP/pp7.out" "pi  = 3\.14159"
./pi_p 1000 0 2>"$TMP/pp_err.out"; check_exit "8 pi_p rechaza T=0" 1 $?

# ------------------------------------------------------------------ fibonacci
echo ""
echo "=== 3. fibonacci.c — hilo trabajador ==="
./fibonacci 10 > "$TMP/fib10.out"
check_grep "9 fibonacci 10 exacto"  "$TMP/fib10.out" "^1 2 3 5 8 13 21 34 55 89$"
./fibonacci 15 > "$TMP/fib15.out"
check_grep "10 fibonacci 15 incluye 987" "$TMP/fib15.out" "610 987$"
./fibonacci 1 > "$TMP/fib1.out"
check_grep "11 fibonacci 1 = 1"     "$TMP/fib1.out" "^1$"
./fibonacci 0 2>"$TMP/fib_err.out"; check_exit "12 fibonacci rechaza N=0" 1 $?

# ------------------------------------------------------------------ fib serial
echo ""
echo "=== 4. fib_serial.c — serial para análisis ==="
./fib_serial 100000 > "$TMP/fs.out"
check_grep "13 fib_serial 100000 reporta tiempo" "$TMP/fs.out" "Tiempo  ="
./fib_serial 5 --print > "$TMP/fsp.out"
check_grep "14 fib_serial --print 5 = 1 2 3 5 8" "$TMP/fsp.out" "^1 2 3 5 8$"

# ------------------------------------------------------------------ resumen
echo ""
echo "==================================================="
if [ "$FAIL" -eq 0 ]; then
    echo "  $(verde "TODAS PASARON"): $PASS/$((PASS + FAIL))"
else
    echo "  $(rojo "FALLARON $FAIL"): $PASS/$((PASS + FAIL)) pasaron"
    for t in "${FAILED_TESTS[@]}"; do echo "    - $t"; done
fi
echo "==================================================="
[ "$FAIL" -eq 0 ]
