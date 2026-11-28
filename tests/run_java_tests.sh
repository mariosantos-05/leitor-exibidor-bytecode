#!/usr/bin/env bash
# Uso: tests/run_java_tests.sh [caminho/para/jvm]
#
# Compila cada programa em tests/java/T*.java com javac --release 8 e
# executa na JVM do projeto, comparando a saida com o expected gerado
# pela JVM real do Java. O T12 e tratado de forma especial (excecao nao
# capturada: verifica codigo de saida, stderr e stdout). Ao final roda
# tambem as fixtures .class do professor em examples/.
set -u

JVM=${1:-build/src/jvm}
DIR=$(cd "$(dirname "$0")" && pwd); DIR=$(dirname "$DIR")/tests/java
OUT=$(mktemp -d); fail=0

echo "== Programas de teste (tests/java) =="
for src in "$DIR"/*.java; do
  name=$(basename "$src" .java)
  javac --release 8 -d "$OUT/$name" "$src" 2>/dev/null || { echo "[SKIP] $name (javac)"; continue; }
  "$JVM" -i "$name" -d "$OUT/$name" > "$OUT/$name.out" 2> "$OUT/$name.err"
  rc=$?
  if [ "$name" = "T12_NaoTratada" ]; then
    exp1='Exception in thread "main" java.lang.ArithmeticException: / by zero'
    got1=$(head -1 "$OUT/$name.err")
    if [ "$rc" = "1" ] && [ "$got1" = "$exp1" ] && grep -q '^antes' "$OUT/$name.out"; then
      echo "[PASS] $name"
    else
      echo "[FAIL] $name (rc=$rc, stderr: $got1)"
      head -5 "$OUT/$name.out"
      fail=1
    fi
    continue
  fi
  if diff -u "$DIR/expected/$name.txt" "$OUT/$name.out" > "$OUT/$name.diff" 2>&1; then
    echo "[PASS] $name"
  else
    echo "[FAIL] $name"; head -20 "$OUT/$name.diff"; fail=1
  fi
done

echo "== Fixtures do professor (examples) =="
for c in fatorial fibonacci FibonacciRec multi vetor2 vetor_8 double_aritmetica double_cast double_logico tableswitch lookupswitch interface_test method_test Belote Excecoes; do
  exp=$(cd examples && java "$c" 2>&1); got=$("$JVM" -i "$c" -d examples 2>&1)
  [ "$exp" = "$got" ] && echo "[PASS] examples/$c" || { echo "[FAIL] examples/$c"; fail=1; }
done
echo "[SKIP] examples/Somar (classe sem main; java real tambem falha)"

exit $fail
