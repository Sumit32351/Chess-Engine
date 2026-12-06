#!/usr/bin/env bash
# Estimates the engine's Elo by playing it against Stockfish limited to
# fixed UCI_Elo levels, then adding each match's Elo difference to the level.
#
# Usage: scripts/elo_gauntlet.sh [levels] [games_per_level]
#   levels           space-separated Stockfish UCI_Elo values (default "1600 1800 2000")
#   games_per_level  even number, played in colour-reversed pairs (default 100)
#
# Environment overrides:
#   ENGINE      path to the engine binary        (default build/engine)
#   STOCKFISH   path to the stockfish binary     (default: stockfish on PATH)
#   CUTECHESS   path to cutechess-cli            (default cutechess/build/cutechess-cli)
#   BOOK        opening book (PGN)               (default books/8moves_v3.pgn)
#   TC          time control                     (default 5+0.05)
#   CONCURRENCY games played at once             (default 5)
#   OUTDIR      where PGNs and logs are written  (default elo_results)
#
# Note: Stockfish's UCI_Elo scale is calibrated for longer time controls, so the
# result is an estimate, not a CCRL rating. Report it together with TC and games.
set -euo pipefail

LEVELS=${1:-"1600 1800 2000"}
GAMES=${2:-100}
ENGINE=${ENGINE:-build/engine}
STOCKFISH=${STOCKFISH:-$(command -v stockfish)}
CUTECHESS=${CUTECHESS:-cutechess/build/cutechess-cli}
BOOK=${BOOK:-books/8moves_v3.pgn}
TC=${TC:-5+0.05}
CONCURRENCY=${CONCURRENCY:-5}
OUTDIR=${OUTDIR:-elo_results}

mkdir -p "$OUTDIR"
rounds=$((GAMES / 2))

echo "engine=$ENGINE tc=$TC games/level=$GAMES levels=[$LEVELS]"
printf '%-9s %-14s %-20s %s\n' "SF Elo" "W-L-D" "Elo diff" "Implied rating"

sum=0; n=0
for level in $LEVELS; do
    log="$OUTDIR/sf$level.log"
    "$CUTECHESS" \
        -engine cmd="$ENGINE" name=mine option.Threads=1 option.Hash=64 \
        -engine cmd="$STOCKFISH" name=sf"$level" \
            option.UCI_LimitStrength=true option.UCI_Elo="$level" option.Threads=1 \
        -each proto=uci tc="$TC" \
        -openings file="$BOOK" format=pgn order=random \
        -repeat -games 2 -rounds "$rounds" -concurrency "$CONCURRENCY" \
        -recover -pgnout "$OUTDIR/sf$level.pgn" > "$log" 2>&1

    score=$(grep -E '^Score of mine vs' "$log" | tail -1 | sed -E 's/.*: ([0-9]+ - [0-9]+ - [0-9]+).*/\1/')
    diff=$(grep -E '^Elo difference' "$log" | tail -1 | sed -E 's/Elo difference: ([-0-9.inf]+) \+\/- ([0-9.na]+).*/\1 +\/- \2/')
    d=${diff%% *}
    implied=$(awk -v l="$level" -v d="$d" 'BEGIN{ if (d ~ /inf|nan/) print "n/a"; else printf "%.0f", l + d }')
    printf '%-9s %-14s %-20s %s\n' "$level" "$score" "$diff" "$implied"
    if [ "$implied" != "n/a" ]; then sum=$((sum + implied)); n=$((n + 1)); fi
done

if [ "$n" -gt 0 ]; then
    echo "Average implied rating: $((sum / n))  (over $n levels, $GAMES games each, tc=$TC)"
fi
