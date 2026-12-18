#!/usr/bin/env bash

N="${1:-10}"

echo "=== SECUENCIAL ==="
/usr/bin/time -f "real=%e user=%U sys=%S" \
    ./secuencial ../data/catalogo.csv ../data/XVPCA.csv > ref_prodcons.tsv

echo "=== PRODCONS (N=$N) ==="
for cfg in "1 1" "1 4" "2 1" "2 4" "4 1" "4 4"; do
    set -- $cfg
    echo "--- H=$1 N=$N B=$2 ---"
    /usr/bin/time -f "real=%e user=%U sys=%S" \
        ./prodcons ../data/catalogo.csv ../data/XVPCA.csv $1 $N $2 > prodcons_out.tsv
    diff -u ref_prodcons.tsv prodcons_out.tsv && echo "OK H=$1 N=$N B=$2" || echo "FALLO H=$1 N=$N B=$2"
done
