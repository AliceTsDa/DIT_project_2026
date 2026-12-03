#!/bin/bash
# Runs ./verify (search + geometric verification) for every D of the
# assignment (1000, 5000, 10000, 25000) and prints one summary table.
#
# Each search method uses the parameters chosen for it in assignment 1
# (results/experiments/chosen.csv). There, IVFPQ used kclusters 0 for
# D = 10000 and 25000, meaning ceil(sqrt(n)). verify needs -kclusters, so
# the actual numbers are written below: n = 10115 -> 101, n = 25100 -> 159.
#
# Usage: ./run_verify.sh [method] [set] [C] [rho] [tau] [T] [p] [adaptive]
#   method:   exact, lsh, hypercube, ivfflat, ivfpq or all   (default: exact)
#   set:      validation, test or both                       (default: validation)
#   C:        candidate images to verify                     (default: 50)
#   rho:      Lowe's ratio                                   (default: 0.8)
#   tau:      inlier threshold in pixels                     (default: 3)
#   T:        maximum RANSAC trials                          (default: 2000)
#   p:        wanted probability                             (default: 0.99)
#   adaptive: 0 or 1                                         (default: 1)
#
# Examples: ./run_verify.sh ivfflat validation 20
#           DS="1000" ./run_verify.sh all     (only D = 1000, for a quick try)
#
# Output files (in results/verify/<method>/), with
# <setting> = C<C>_rho<rho>_tau<tau>_T<T>_p<p>_a<adaptive>:
#   <set>_D<D>_<setting>.txt   output file (format of the assignment)
#   <set>_D<D>_<setting>.log   everything the program printed
#   summary_<setting>.txt      the table below

# Work from the folder of this script (code/), so it can be started from
# anywhere.
cd "$(dirname "$0")" || exit 1

METHOD=${1:-exact}
SET=${2:-validation}
C=${3:-50}
RHO=${4:-0.8}
TAU=${5:-3}
T=${6:-2000}
P=${7:-0.99}
ADAPTIVE=${8:-1}

VOCAB=256
S=500
SEED=1
DS=${DS:-"1000 5000 10000 25000"}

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

# Value of a "Key: value" line of an output file, or "-" if it is missing
#   get_value <key> <file>
get_value() {
    local value
    value=$(grep -m 1 "^$1: " "$2" | sed "s/^$1: //")
    if [ -z "$value" ]; then
        value="-"
    fi
    echo "$value"
}

SETTING="C${C}_rho${RHO}_tau${TAU}_T${T}_p${P}_a${ADAPTIVE}"
FORMAT="%-10s %6s | %8s %8s | %8s %8s | %10s %10s | %7s %7s %9s\n"

for method in $METHODS; do
    OUT_DIR=results/verify/$method
    mkdir -p "$OUT_DIR"
    SUMMARY="$OUT_DIR/summary_$SETTING.txt"

    {
        echo "$method, K = $VOCAB, S = $S, seed = $SEED"
        echo "C = $C, rho = $RHO, tau = $TAU, T = $T, p = $P, adaptive = $ADAPTIVE"
        printf "$FORMAT" "set" "D" "mAP bef" "mAP aft" "R@10 bef" "R@10 aft" \
            "cand (ms)" "verif (ms)" "valid" "acc5px" "corner px"
    } > "$SUMMARY"

    for set in $SETS; do
        for D in $DS; do
            params=$(method_params "$method" "$D") || exit 1
            name="${set}_D${D}_${SETTING}"
            file="$OUT_DIR/$name.txt"
            log="$OUT_DIR/$name.log"
            echo "Running $method $name ..."

            ./verify -set "$set" -D "$D" -vocab "$VOCAB" -S "$S" -seed "$SEED" \
                     -C "$C" -rho "$RHO" -tau "$TAU" -T "$T" -p "$P" -adaptive "$ADAPTIVE" \
                     -o "$file" -$method $params > "$log" 2>&1
            if [ $? -ne 0 ]; then
                echo "Error: run $method $name failed, see $log"
                exit 1
            fi

            printf "$FORMAT" "$set" "$D" \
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

    echo
    cat "$SUMMARY"
done
