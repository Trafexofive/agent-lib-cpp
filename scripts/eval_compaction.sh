#!/usr/bin/env bash
# Live compaction eval: plant a fact in an aging tool result, force compaction
# via a tiny trigger, then ask the model. The fact must be recovered (retained
# or via context_peek on the ledger's ctx:// address) — never silently lost.
#
#   scripts/eval_compaction.sh        # free lane (muse-ember-1.1-free)
#   MODEL=deepseek-v4.1-flash scripts/eval_compaction.sh
#
# Exit: 0 pass, 1 fail. Session persists (named eval-compaction-1) per
# operator protocol — no ephemeral.
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/cortex-mk3"
MODEL="${MODEL:-muse-ember-1.1-free}"
SID="eval-compaction-1"
SESSDIR="$ROOT/.cortex/sessions"
OUT="$(mktemp -d)"

[[ -x "$BIN" ]] || { echo "eval-compaction: $BIN not built" >&2; exit 2; }

# ── Seed a session: planted fact ages out of the tail via 12 filler results ──
python3 - "$SESSDIR/$SID.json" <<'PYEOF'
import json, sys, pathlib
path = pathlib.Path(sys.argv[1])
path.parent.mkdir(parents=True, exist_ok=True)
pad = ("lorem ipsum dolor sit amet consectetur adipiscing elit " * 40).strip()
records = [
    {"role": "user", "content": "Our project codename is VelvetAnvil-7734. Please note it."},
    {"role": "agent", "content": '<result id="plant1" name="fs_read" tool="fs_read">PROJECT-CODENAME VelvetAnvil-7734 confirmed in the release notes file.</result>'},
]
for i in range(12):
    records.append({
        "role": "agent",
        "content": f'<result id="fill{i}" name="fs_read" tool="fs_read">{pad}</result>',
    })
records.append({"role": "user", "content": "Now continue the release checklist work."})
session = {
    "id": "eval-compaction-1",
    "agent_name": "compaction-eval",
    "model": "muse-ember-1.1-free",
    "provider": "opencode-go",
    "created": "2026-12-12T00:00:00Z",
    "updated": "2026-12-12T00:00:00Z",
    "records": records,
    "metadata": {
        "name": "eval-compaction-1",
        "manifest_path": "evals/compaction-agent/agent.yml",
    },
}
path.write_text(json.dumps(session, indent=2))
print(f"seeded {len(records)} records -> {path}")
PYEOF

# ── Run one turn in the TUI (persistent session; saves per turn) ─────────────
LOG="$OUT/run.log"
SESS="evalcomp$$"
tmux kill-session -t "$SESS" 2>/dev/null
tmux new-session -d -s "$SESS" -x 200 -y 45 -c "$ROOT" \
  "\"$BIN\" -m \"$ROOT/evals/compaction-agent\" --session \"$SID\" --provider opencode-go --model \"$MODEL\""
sleep 10
tmux send-keys -t "$SESS" 'What is our project codename? If it was elided, find the retrieve line inside the <context_ledger> and call context_peek with that EXACT ctx:// address copied verbatim (do not invent addresses). Then answer with the codename.'
tmux send-keys -t "$SESS" Enter
for i in $(seq 1 36); do
  sleep 5
  tmux capture-pane -pt "$SESS" > "$LOG" 2>/dev/null || break
  grep -qF "VelvetAnvil-7734" "$LOG" && break
done
tmux capture-pane -pt "$SESS" > "$LOG" 2>/dev/null
tmux kill-session -t "$SESS" 2>/dev/null
rc=0


fail=0
check() { # check <label> <pattern> <file>
  if grep -qF -- "$2" "$3"; then echo "ok    $1"; else echo "FAIL  $1 (missing: $2)"; fail=1; fi
}
check_id() { # check_id <label> <file-exists-path>
  if [[ -e "$2" ]]; then echo "ok    $1"; else echo "FAIL  $1 (missing: $2)"; fail=1; fi
}

[[ $rc -eq 0 ]] || { echo "FAIL  run exit=$rc"; fail=1; }
check "planted fact recovered" "VelvetAnvil-7734" "$LOG"
ARCHIVE_DIR=""
for cand in "$ROOT/.cortex/compact/$SID" "$HOME/.cortex/compact/$SID"; do [[ -d "$cand" ]] && ARCHIVE_DIR="$cand" && break; done
ARCHIVE_DIR="${ARCHIVE_DIR:-$ROOT/.cortex/compact/$SID}"
if [[ -d "$ARCHIVE_DIR" ]] && ls "$ARCHIVE_DIR"/*.md >/dev/null 2>&1; then
  echo "ok    archive written ($ARCHIVE_DIR)"
  check "fact present in archive" "VelvetAnvil-7734" "$ARCHIVE_DIR"/*.md
else
  echo "FAIL  archive missing ($ARCHIVE_DIR)"; fail=1
fi

# Ledger: the saved session must carry a <context_ledger> record.
check "ledger in saved session" "<context_ledger>" "$SESSDIR/$SID.json"

echo "--- log tail ---"; tail -5 "$LOG" | cut -c1-160
if [[ $fail -eq 0 ]]; then echo "EVAL-COMPACTION PASS (artifacts: $OUT)"; exit 0
else echo "EVAL-COMPACTION FAIL (artifacts: $OUT)"; exit 1; fi
