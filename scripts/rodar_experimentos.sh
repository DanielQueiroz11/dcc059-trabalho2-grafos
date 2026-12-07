#!/usr/bin/env bash
set -euo pipefail

BIN="$(dirname "$0")/../mlst"
CSV="${CSV:-resultados/resultados.csv}"
ALPHAS="${ALPHAS:-0.05 0.15 0.30}"
ALPHAS_REAT="${ALPHAS_REAT:-0.05,0.10,0.15,0.20,0.25,0.30,0.40,0.50}"
ITER_RAND="${ITER_RAND:-30}"
ITER_REAT="${ITER_REAT:-300}"
BLOCO="${BLOCO:-30}"
EXECUCOES="${EXECUCOES:-10}"
SOLUCOES="${SOLUCOES:-resultados/solucoes}"

mkdir -p "$(dirname "$CSV")" "$SOLUCOES"

instancias=()
for a in "$@"; do
    if [ -d "$a" ]; then
        while IFS= read -r f; do instancias+=("$f"); done < <(ls "$a"/*.txt | sort)
    else
        instancias+=("$a")
    fi
done

for inst in "${instancias[@]}"; do
    nome="$(basename "$inst" .txt)"
    echo ">>> $nome"
    for ((k = 1; k <= EXECUCOES; k++)); do
        "$BIN" guloso "$inst" --csv "$CSV" --saida "$SOLUCOES/${nome}_guloso_$k.txt" > /dev/null
        for a in $ALPHAS; do
            "$BIN" randomizado "$inst" --alpha "$a" --iter "$ITER_RAND" --csv "$CSV" \
                --saida "$SOLUCOES/${nome}_rand${a}_$k.txt" > /dev/null
        done
        "$BIN" reativo "$inst" --alphas "$ALPHAS_REAT" --iter "$ITER_REAT" --bloco "$BLOCO" \
            --csv "$CSV" --saida "$SOLUCOES/${nome}_reativo_$k.txt" > /dev/null
    done
done
echo "Resultados em $CSV"
