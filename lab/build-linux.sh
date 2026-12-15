#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/sema_check.o" "$tmp/stack.o" "$tmp/vm.o" "$tmp/vm_check.o" "$tmp/calls.o" "$tmp/calls_check.o" "$tmp/chains.o" "$tmp/chains_check.o" "$tmp/batch.o" "$tmp/batch_check.o" "$tmp/leaf_check.o" "$tmp/leaf.o" "$tmp/check.o" "$tmp/generated.o" "$tmp/linux.o"; rmdir "$tmp"' EXIT
case "${1:-demo}" in
  demo) python3 recomp.py; sources="generated.c check.c"; flag=-DDEMO; output=teste-steamos ;;
  sema) sources="vm.c sema_check.c"; flag=-DSEMA_TEST; output=teste-sema-steamos ;;
  stack) sources="vm.c stack.c"; flag=-DSTACK_TEST; output=teste-pilha-steamos ;;
  vm) sources="batch.c calls.c vm.c vm_check.c"; flag=-DVM_TEST; output=teste-memoria-steamos ;;
  calls) sources="batch.c calls.c calls_check.c"; flag=-DCALLS; output=teste-chamadas-steamos ;;
  chains) sources="batch.c chains.c chains_check.c"; flag=-DCHAINS; output=teste-pares-steamos ;;
  batch) sources="batch.c batch_check.c"; flag=-DBATCH; output=teste-lote-steamos ;;
  leaf) sources="leaf.c leaf_check.c"; flag=-DLEAF; output=teste-rotina-steamos ;;
  *) echo "use demo, leaf, batch, chains, calls, vm, stack ou sema" >&2; exit 1 ;;
esac
for src in $sources linux.S; do
    clang "$flag" --target=x86_64-linux-gnu -O2 -ffreestanding -fno-stack-protector -DFREESTANDING -DCOMPARE_NATIVE -c "$src" -o "$tmp/${src%.*}.o"
done
"${LLD:-ld.lld}" -static -z noexecstack -o "$output" "$tmp"/*.o
