#!/usr/bin/env bash
# qa_cli.sh — CLI surface QA: golden help captures + drift assertions.
#   QA_BLESS=1 scripts/qa_cli.sh   # (re)write goldens from current binary
#   scripts/qa_cli.sh              # diff against goldens + drift checks
# Goldens live in scripts/qa_cli_golden/ and are committed. Any intentional
# CLI surface change must re-bless in the same commit.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT" || exit 2
BIN="${QA_BIN:-$ROOT/cortex-mk3}"
GOLD="$ROOT/scripts/qa_cli_golden"
fails=0
mkdir -p "$GOLD"

golden() { # name args...
  local name="$1"; shift
  local f="$GOLD/$name.txt"
  if [ "${QA_BLESS:-0}" = 1 ]; then
    "$BIN" "$@" > "$f" 2>&1 || true
    echo "blessed $name"
    return 0
  fi
  if [ ! -f "$f" ]; then echo "FAIL  $name (no golden; run QA_BLESS=1)"; fails=$((fails+1)); return 0; fi
  if ! diff -u "$f" <("$BIN" "$@" 2>&1) > /tmp/qa_cli_diff.txt; then
    echo "FAIL  $name (golden drift; re-bless only if intentional)"; fails=$((fails+1))
    head -20 /tmp/qa_cli_diff.txt | sed 's/^/      /'
  else
    echo "ok    $name"
  fi
}

# Drift: every provider list --providers reports must appear in --help.
drift_check() {
  local listed helpList missing=0
  listed=$("${BIN}" list --providers 2>/dev/null | awk 'NR>2 && $1!="" {print $1}')
  helpList=$("${BIN}" --help 2>/dev/null | sed -n 's/.*LLM provider (\([^)]*\)).*/\1/p' | tr ',' ' ')
  for p in $listed; do
    case " $helpList " in
      *" $p "*) ;;
      *) echo "FAIL  drift: provider '$p' missing from --help list"; missing=$((missing+1)) ;;
    esac
  done
  [ "$missing" -eq 0 ] && echo "ok    drift: help covers all providers"
  fails=$((fails+missing))
  return 0
}

golden help-general --help
golden help-list list --help
golden version --version
drift_check

if [ "$fails" -eq 0 ]; then echo "QA CLI PASS"; else echo "QA CLI FAIL: $fails"; fi
exit $((fails > 0))
