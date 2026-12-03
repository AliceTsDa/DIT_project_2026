#!/bin/bash
# Runs ./verify (search + geometric verification) for every D of the
# assignment (1000, 5000, 10000, 25000) and prints one summary table.
#
# Each search method uses the parameters chosen for it in assignment 1
# (assignment1/code/results/experiments/chosen.csv). There, IVFPQ used kclusters 0 for
# D = 10000 and 25000, meaning ceil(sqrt(n)). verify needs -kclusters, so
# the actual numbers are written below: n = 10115 -> 101, n = 25100 -> 159.
#
# Usage: ./run_verify.sh [method] [set] [C] [rho] [tau] [T] [p] [adaptive]
#   method:   exact, lsh, hypercube, ivfflat, ivfpq or all   (default: exact)
#   set:      validation, test or both                       (default: validation)
#   C:        values of C, increasing, comma separated       (default: 20,50,100)
#             (one run with the largest C gives every C, see -Clist)
#   rho:      Lowe's ratio                                   (default: 0.8)
#   tau:      inlier threshold in pixels                     (default: 3)
#   T:        maximum RANSAC trials                          (default: 2000)
#   p:        wanted probability                             (default: 0.99)
#   adaptive: 0 or 1                                         (default: 1)
#
# Examples: ./run_verify.sh all both                 (the whole grid)
#           ./run_verify.sh exact validation 50 0.7  (one value of rho)
#           DS="1000" ./run_verify.sh all            (only D = 1000, for a quick try)
#
# The nearest neighbors of the SIFT matching are cached in cache/matches
# (-matchcache 1), so every (query, image) pair is matched only once over
# all runs. The verification time then uses the matching time stored with
# the pair. MATCHCACHE=0 ./run_verify.sh ... matches everything again.
#
# Output files (in results/verify/<method>/), with
# <setting> = rho<rho>_tau<tau>_T<T>_p<p>_a<adaptive>:
#   <set>_D<D>_<setting>_C<C>.txt     output file of one C (format of the assignment)
#   <set>_D<D>_<setting>_C<list>.log  everything the program printed (list: 20-50-100)
#   summary_<set>_<setting>.txt       the table below (<set> as given: validation, test or both)

# Work from the folder of this script (code/), so it can be started from
# anywhere.
cd "$(dirname "$0")" || exit 1

METHOD=${1:-exact}
SET=${2:-validation}
C=${3:-20,50,100}
RHO=${4:-0.8}
TAU=${5:-3}
T=${6:-2000}
P=${7:-0.99}
ADAPTIVE=${8:-1}

VOCAB=256
S=500
SEED=1
DS=${DS:-"1000 5000 10000 25000"}
MATCHCACHE=${MATCHCACHE:-1}

if [ "$METHOD" = "all" ]; then
    METHODS="exact lsh hypercube ivfflat ivfpq"
else
    METHODS="$METHOD"
fi

if [ "$SET" = "both" ]; then
    SETS="validation test"
elif [ "$SET" = "validation" ] || [ "$SET" = "test" ]; then
    SETS="$SET"
else
    echo "Error: set must be validation, test or both"
    exit 1
fi

if [ ! -x ./verify ]; then
    echo "Error: ./verify not found, run make first"
    exit 1
fi

# Parameters of a method for a given D, chosen in assignment 1
#   method_params <method> <D>
method_params() {
    case "$1_$2" in
        exact_*)          echo "" ;;
        lsh_1000)         echo "-k 6 -L 5 -w 0.2" ;;
        lsh_5000)         echo "-k 6 -L 5 -w 0.2" ;;
        lsh_10000)        echo "-k 6 -L 5 -w 0.2" ;;
        lsh_25000)        echo "-k 4 -L 10 -w 0.1" ;;
        hypercube_1000)   echo "-kproj 8 -w 0.4 -M 446 -probes 50" ;;
        hypercube_5000)   echo "-kproj 8 -w 0.4 -M 2046 -probes 500" ;;
        hypercube_10000)  echo "-kproj 12 -w 0.4 -M 4046 -probes 500" ;;
        hypercube_25000)  echo "-kproj 12 -w 0.4 -M 5023 -probes 50" ;;
        ivfflat_1000)     echo "-kclusters 68 -nprobe 5" ;;
        ivfflat_5000)     echo "-kclusters 144 -nprobe 5" ;;
        ivfflat_10000)    echo "-kclusters 202 -nprobe 10" ;;
        ivfflat_25000)    echo "-kclusters 318 -nprobe 10" ;;
        ivfpq_1000)       echo "-kclusters 68 -nprobe 5 -M 32 -nbits 8" ;;
        ivfpq_5000)       echo "-kclusters 144 -nprobe 5 -M 64 -nbits 8" ;;
        ivfpq_10000)      echo "-kclusters 101 -nprobe 5 -M 64 -nbits 8" ;;
        ivfpq_25000)      echo "-kclusters 159 -nprobe 10 -M 32 -nbits 8" ;;
        *)
            echo "Error: unknown method or D: $1, $2" >&2
            exit 1
            ;;
    esac
}

# Value of a "Key: value" line of an output file (numbers rounded to 4
# decimals), or "-" if it is missing
#   get_value <key> <file>
get_value() {
    local value
    value=$(grep -m 1 "^$1: " "$2" | sed "s/^$1: //" |
            awk '{ if ($1 ~ /^[0-9.]+$/) printf "%.4f", $1; else printf "%s", $1 }')
    if [ -z "$value" ]; then
        value="-"
    fi
    echo "$value"
}

SETTING="rho${RHO}_tau${TAU}_T${T}_p${P}_a${ADAPTIVE}"
CLIST=$(echo "$C" | tr ',' ' ')
FORMAT="%-10s %6s %4s | %8s %8s | %8s %8s | %10s %10s | %7s %7s %9s\n"

for method in $METHODS; do
    OUT_DIR=results/verify/$method
    mkdir -p "$OUT_DIR"
    SUMMARY="$OUT_DIR/summary_${SET}_$SETTING.txt"

    {
        echo "$method, K = $VOCAB, S = $S, seed = $SEED"
        echo "rho = $RHO, tau = $TAU, T = $T, p = $P, adaptive = $ADAPTIVE, match cache = $MATCHCACHE"
        printf "$FORMAT" "set" "D" "C" "mAP bef" "mAP aft" "R@10 bef" "R@10 aft" \
            "cand (ms)" "verif (ms)" "valid" "acc5px" "corner px"
    } > "$SUMMARY"

    for set in $SETS; do
        for D in $DS; do
            params=$(method_params "$method" "$D") || exit 1
            name="${set}_D${D}_${SETTING}"
            log="$OUT_DIR/${name}_C$(echo "$C" | tr ',' '-').log"
            echo "Running $method $name, C = $C ..."

            # verify adds _C<C> to the output name for every C
            ./verify -set "$set" -D "$D" -vocab "$VOCAB" -S "$S" -seed "$SEED" \
                     -Clist "$C" -matchcache "$MATCHCACHE" \
                     -rho "$RHO" -tau "$TAU" -T "$T" -p "$P" -adaptive "$ADAPTIVE" \
                     -o "$OUT_DIR/$name.txt" -$method $params > "$log" 2>&1
            if [ $? -ne 0 ]; then
                echo "Error: run $method $name failed, see $log"
                exit 1
            fi

            for c in $CLIST; do
                file="$OUT_DIR/${name}_C$c.txt"
                printf "$FORMAT" "$set" "$D" "$c" \
                    "$(get_value MeanBeforeMAP@10 "$file")" \
                    "$(get_value MeanAfterMAP@10 "$file")" \
                    "$(get_value MeanBeforeRecall@10 "$file")" \
                    "$(get_value MeanAfterRecall@10 "$file")" \
                    "$(get_value AverageCandidateTimeMs "$file")" \
                    "$(get_value AverageVerificationTimeMs "$file")" \
                    "$(get_value ValidHomographyRate "$file")" \
                    "$(get_value AccurateHomographyRate5px "$file")" \
                    "$(get_value MeanCornerErrorPx "$file")" >> "$SUMMARY"
            done
        done
    done

    echo
    cat "$SUMMARY"
done
