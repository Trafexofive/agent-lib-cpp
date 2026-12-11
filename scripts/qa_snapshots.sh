#!/usr/bin/env bash
# qa_snapshots.sh — visual QA for cortex-mk3 TUI.
# Drives the hub through transitions in tmux, captures pane snapshots, and
# asserts invariants that catch the recurring render-bug classes:
#   - stray fragment lines (leftover glyphs like ^ *go$ / ^ *er$)
#   - raw protocol XML leaking into chat/hub text (<action, <harness)
#   - U+FFFD replacement characters (multibyte truncation)
# Snapshots land in .artifacts/qa/<stamp>/ with a report.txt verdict line
# per scenario. Exit 1 if any assertion fails.
# Usage: scripts/qa_snapshots.sh [scenario ...]   (default: all)
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT" || exit 2
STAMP=$(date +%Y%m%d-%H%M%S)
OUT="$ROOT/.artifacts/qa/$STAMP"
mkdir -p "$OUT"
REPORT="$OUT/report.txt"
: > "$REPORT"
BIN="${QA_BIN:-$ROOT/cortex-mk3}"
fails=0

note() { echo "$*" | tee -a "$REPORT"; }
shot() { # name
  tmux capture-pane -pt qa > "$OUT/$1.txt"
}
check() { # scenario file pattern description
  if grep -qE "$2" "$3"; then
    note "FAIL  $1  $4"; fails=$((fails+1))
  else
    note "ok    $1  $4"
  fi
}
check_present() { # scenario pattern file description — match required
  if grep -qE "$2" "$3"; then
    note "ok    $1  $4"
  else
    note "FAIL  $1  $4"; fails=$((fails+1))
  fi
}
frag_check() { # scenario file — stray fragment lines: only spaces + go/er/pp tokens
  if grep -qE '^ {10,}(go|er|pp|ng|in)$' "$2"; then
    note "FAIL  $1  stray fragment lines"; fails=$((fails+1))
    grep -nE '^ {10,}(go|er|pp|ng|in)$' "$2" | head -4 | sed 's/^/      /' >> "$REPORT"
  else
    note "ok    $1  no stray fragments"
  fi
}

start() { # session-name extra-args...
  tmux kill-session -t qa 2>/dev/null
  tmux new-session -d -s qa -x 200 -y 45 -c "$ROOT" "$BIN --name qa-$1 ${2:-}"
  sleep 7
}
stop() { tmux kill-session -t qa 2>/dev/null; }
keys() { sleep "${1:-1}"; shift; for k in "$@"; do tmux send-keys -t qa "$k"; sleep 0.35; done; sleep 1.2; }

sc_hub_tour() {
  start tour
  shot 01-home; frag_check hub-tour "$OUT/01-home.txt"
  keys 1 s; shot 02-sessions; frag_check hub-tour "$OUT/02-sessions.txt"
  keys 1 l; shot 03-relics; frag_check hub-tour "$OUT/03-relics.txt"
  keys 1 g; shot 04-home-again; frag_check hub-tour "$OUT/04-home-again.txt"
  keys 1 a; keys 1 0; shot 05-manifests; frag_check hub-tour "$OUT/05-manifests.txt"
  cut -c110- "$OUT/05-manifests.txt" > "$OUT/05-manifests-detail.txt"
  check_present hub-tour 'launchable|engine' "$OUT/05-manifests-detail.txt" "detail card present on right"
  check hub-tour '╭|╰' "$OUT/05-manifests.txt" "no card outline glyphs"
  keys 1 w; shot 06-workflows; frag_check hub-tour "$OUT/06-workflows.txt"
  keys 1 C-k; keys 0 C-k; keys 0 C-k; tmux send-keys -t qa Enter; sleep 2; shot 07-settings; frag_check hub-tour "$OUT/07-settings.txt"
  stop
}

sc_help() {
  start help
  keys 1 s; keys 1 '?'; shot 10-help-sessions
  check_present help-card 'HELP.*Sessions.*Keys' "$OUT/10-help-sessions.txt" "help sheet header present"
  check help-card '<action|<harness' "$OUT/10-help-sessions.txt" "no raw XML in help"
  stop
}

sc_nested() {
  local sid
  sid=$(ls -t .cortex/state/*.json 2>/dev/null | grep -v subagent | head -1 | xargs -r basename | sed 's/\.json$//')
  if [ -z "$sid" ]; then note "skip  nested (no root session found)"; return; fi
  tmux kill-session -t qa 2>/dev/null
  tmux new-session -d -s qa -x 140 -y 40 -c "$ROOT" "$BIN --session $sid --name qa-nested"
  sleep 7; keys 1 Escape; tmux send-keys -t qa g; sleep 0.3; tmux send-keys -t qa g; sleep 0.8
  keys 1 j; keys 0 j; tmux send-keys -t qa Enter; sleep 2; shot 20-nested
  check nested '<action|<harness|</you_must>' "$OUT/20-nested.txt" "no raw protocol XML in drilled view"
  check nested '�' "$OUT/20-nested.txt" "no replacement chars"
  stop
}

sc_sessions() {
  start sess
  keys 1 s; shot 30-sessions-default
  check_present sessions 'SESSIONS' "$OUT/30-sessions-default.txt" "sessions header rendered"
  keys 1 u; shot 31-sessions-subs-on
  check sessions '<action|<harness' "$OUT/31-sessions-subs-on.txt" "no raw XML in sessions list"
  stop
}

ran=0
for sc in ${@:-hub-tour help nested sessions}; do
  case "$sc" in
    hub-tour) sc_hub_tour ;;
    help) sc_help ;;
    nested) sc_nested ;;
    sessions) sc_sessions ;;
    *) note "unknown scenario: $sc"; fails=$((fails+1)) ;;
  esac
  ran=$((ran+1))
done

note ""
if [ "$fails" -eq 0 ]; then note "QA PASS ($ran scenarios) — snapshots in .artifacts/qa/$STAMP"; else note "QA FAIL: $fails assertion(s) — snapshots in .artifacts/qa/$STAMP"; fi
exit $((fails > 0))
