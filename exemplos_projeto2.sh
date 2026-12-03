#!/bin/bash
# Exemplos do Projeto 2: indexa os dois datasets com as 3 arvores e executa buscas simples e complexas.
# Uso: make && ./exemplos_projeto2.sh      (indices em indices/, saidas e metricas em resultados/)
set -e
NASA="asteroid_dataset.csv"
CHAM="chamados_dataset.csv"
mkdir -p indices resultados

for T in abb avl rubro_negra; do
  # --- NASA ---
  ./trabalho --mode index --reader nasa --input $NASA --tree $T --key year \
      --index indices/nasa_year.$T.idx --limit 0 > resultados/nasa_index_year.$T.txt
  ./trabalho --mode index --reader nasa --input $NASA --tree $T --key on_sentry_list \
      --index indices/nasa_sentry.$T.idx --limit 0 > resultados/nasa_index_sentry.$T.txt
  ./trabalho --mode search --reader nasa --input $NASA \
      --index indices/nasa_year.$T.idx \
      --query consultas/p2_nasa_simples.txt --output resultados/nasa_simples.$T.csv > resultados/nasa_simples.$T.txt
  ./trabalho --mode search --reader nasa --input $NASA \
      --index indices/nasa_year.$T.idx --index indices/nasa_sentry.$T.idx \
      --query consultas/p2_nasa_complexa.txt --output resultados/nasa_complexa.$T.csv > resultados/nasa_complexa.$T.txt

  # --- Chamados ---
  ./trabalho --mode index --reader chamados --input $CHAM --tree $T --key unidade \
      --index indices/cham_unidade.$T.idx --limit 0 > resultados/cham_index_unidade.$T.txt
  ./trabalho --mode index --reader chamados --input $CHAM --tree $T --key situacao \
      --index indices/cham_situacao.$T.idx --limit 0 > resultados/cham_index_situacao.$T.txt
  ./trabalho --mode search --reader chamados --input $CHAM \
      --index indices/cham_unidade.$T.idx \
      --query consultas/p2_chamados_simples.txt --output resultados/cham_simples.$T.csv > resultados/cham_simples.$T.txt
  ./trabalho --mode search --reader chamados --input $CHAM \
      --index indices/cham_unidade.$T.idx --index indices/cham_situacao.$T.idx \
      --query consultas/p2_chamados_complexa.txt --output resultados/cham_complexa.$T.csv > resultados/cham_complexa.$T.txt
done

# As tres arvores devem exportar exatamente os mesmos registros
for P in nasa_simples nasa_complexa cham_simples cham_complexa; do
  if cmp -s resultados/$P.abb.csv resultados/$P.avl.csv && cmp -s resultados/$P.avl.csv resultados/$P.rubro_negra.csv; then
    echo "$P: saidas identicas nas 3 arvores"
  else
    echo "$P: SAIDAS DIFERENTES"; exit 1
  fi
done
