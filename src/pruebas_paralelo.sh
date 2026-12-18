echo "=== SECUENCIAL ==="
/usr/bin/time -f "real=%e user=%U sys=%S" \
    ./secuencial ../data/catalogo.csv ../data/XVPCA.csv > ref_small.tsv

echo "=== PARALELO ==="
for cfg in "1 1" "1 100" "1 1000" "2 1" "2 10" "2 100" "2 1000" "4 1" "4 100" "4 1000"; do
    set -- $cfg
    echo "--- H=$1 N=$2 ---"
    /usr/bin/time -f "real=%e user=%U sys=%S" \
        ./paralelo ../data/catalogo.csv ../data/XVPCA.csv $1 $2 > par_small.tsv
    diff -u ref_small.tsv par_small.tsv && echo "OK H=$1 N=$2" || echo "FALLO H=$1 N=$2"
done
