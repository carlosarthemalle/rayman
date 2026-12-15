#!/bin/bash
set -o pipefail
cd "$(dirname "$0")" || exit 1
pkg="EP0001-PPSA34056_00-GAME000000000000.pkg"
log="lab/demo-$(date +%Y%m%d-%H%M%S)-$$.txt"
run_demo() {
    printf '\n  RAYMAN   /   Laboratório de inicialização     •     PPSA34056\n'
    printf '  ──────────────────────────────────────────────────────────────\n'
    printf '  Interpretação parcial do PKG local em modo de leitura.\n'
    printf '  Serviços do sistema simulados. Sem vídeo, áudio ou menu.\n\n'
    if [[ ! -r "$pkg" ]]; then
        echo "  PKG ausente. Mantenha o pacote original ao lado deste atalho."
        return 1
    fi
    if [[ ! -x lab/demo-inicio ]]; then
        echo "  Executável ausente. Confira a pasta lab."
        return 1
    fi
    ./lab/demo-inicio "$pkg"
}
run_demo 2>&1 | tee "$log"
status=$?
if [[ $status -ne 0 ]]; then echo "  Falha na demonstração (código $status)."; fi
printf '\n  Relatório salvo em %s\n' "$log"
if [[ -t 0 ]]; then read -r -p '  Pressione Enter para fechar. ' resposta; fi
exit "$status"
