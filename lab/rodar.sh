#!/bin/sh
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
report="resultado-$(date +%Y%m%d-%H%M%S)-$$.txt"
run_tests() {
    echo "Linux $(uname -r) / $(uname -m)"
    sha256sum -c SHA256SUMS || return 1
    passed=0
    for test in teste-steamos teste-rotina-steamos teste-lote-steamos teste-pares-steamos teste-chamadas-steamos teste-memoria-steamos teste-pilha-steamos teste-sema-steamos; do
        echo "=== $test ==="
        if chmod u+x "$test" && "./$test"; then
            passed=$((passed+1))
        else
            echo "Falha com codigo $?"
        fi
    done
    echo "Aprovados: $passed/8"
    [ "$passed" -eq 8 ]
}
status=0
run_tests >"$report" 2>&1 || status=$?
cat "$report"
echo "Relatorio: $report"
exit "$status"
