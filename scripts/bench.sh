#!/usr/bin/env bash
# Run the solver over every .cnf in a directory and print timings.
# Usage: ./scripts/bench.sh benchmarks/
set -u
DIR="${1:-benchmarks}"
SOLVER="./build/minicdcl"

printf "%-28s %-14s %10s %12s\n" "INSTANCE" "RESULT" "CONFLICTS" "SECONDS"
printf "%s\n" "----------------------------------------------------------------------"

for f in "$DIR"/*.cnf; do
    [ -e "$f" ] || continue
    out=$("$SOLVER" "$f" 2>&1)
    res=$(echo "$out"  | grep -o "s [A-Z]*" | head -1 | cut -d' ' -f2)
    conf=$(echo "$out" | grep "c conflicts:" | grep -o '[0-9]*')
    secs=$(echo "$out" | grep "c time:" | awk '{print $3}')
    printf "%-28s %-14s %10s %12s\n" "$(basename "$f")" "${res:-?}" "${conf:-0}" "${secs:-?}"
done
