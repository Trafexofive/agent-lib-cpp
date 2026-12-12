# TODO — live backlog (entry point)

Single entry point. If you are picking this repo back up after a context reset,
read this, then follow the pointers. Do not re-derive facts that live here.

## Where truth lives

| Question | File |
|----------|------|
| What is the runtime, how do layers separate | `docs/CONTINUATION.md` |
| Current status + session history + open decisions | `docs/AGENDA.md` |
| Compaction/filtering design, invariants, decisions | `docs/COMPACTION_PLAN.md` |
| Idea-level backlog (unscheduled) | `manifests/PLANNED.md` |
| Ticket-level (scheduled, evidence-linked) | `docs/TICKETS.md` |
| Keybinds | `docs/TUI_KEYBINDS.md` |
| Perf notes | `docs/CORTEX_PERFORMANCE.md` |

## Verify before you claim anything

```
make all -j$(nproc) && make install
make test-compaction && make test-pill && make eval
```

`make install` is mandatory — the operator runs `cortex-mk3` from PATH, not the
repo binary. "My change did nothing" has been the install step every time.

---

## 1. Compaction trust (active plan)

Phase A remainder, in order:

- [ ] **A8** archive completeness + atomicity + **fail closed**. Last hole where
      a marker can point at a write that never landed. Temp file + rename, archive
      index, abort the compaction if the write fails.
- [ ] **A1.3/A1.4** explicit `LineKind → policy key` table (no implicit
      fallthrough to `defaultPolicy`); reject unknown `tags:` keys at load.
- [ ] **A3** explicit `SourceClass` (Instruction / Source / Narrative / Chrome)
      with levels; `never_drop` demoted to an additive user list.
- [ ] **A2.2/A2.3** marker carries an address; assert in debug; marker budget
      counted in post-transform length.
- [ ] **E2** property/fuzz: 10k generated histories × every profile, shrinking.

Then: **C1** context ledger (replaces the count-only note), **C2** `ctx://`
addresses resolved by `context_peek`, **B1** filter/trigger split shared with
trim, **B2/B3/B4** profiles-as-data + loud validation + safe defaults,
**C3** real `summarize_llm`, **D1..D3** observability + replay, **F1..F4**
migration + manifest audit. Detail and invariants: `docs/COMPACTION_PLAN.md`.

## 2. TUI / chat

- [ ] **Chat alt/WIP view** — clone the main chat view, iterate on the copy.
      Not started.
- [ ] Sessions page: shipped the redesign (ordering, columns, armed rows, hints);
      still wants an eye pass while live.
- [ ] Manifests page: same treatment as Sessions — not done.
- [ ] Drop cost: Manifests/Workflows/Relics paint in **12–14ms** (Home/Sessions/
      Settings are 2ms). `drawKindRegistry` measured 10.2ms for Relics via
      ScopedProbe. Needs the same per-frame-work treatment.
- [ ] Chat context powers (operator's list): pop/undo a block, multi-select,
      V-line range selection piped into a tool, `/ask` with explicitly
      highlighted context.
- [ ] Artifacts frontend/UX — backend-shaped today.
- [ ] Alt views cleanup: the "graph" is meant to be an infinite 2D canvas
      representation of context, not a diagram.
- [ ] Remove remaining box-corner chrome anywhere it still exists (pill and help
      card are already flat).

## 3. Harness / agents

- [x] **exec default timeout raised 30s -> 300s** (948fb3b) — too low for builds. The coder agent hit
      it and diagnosed it as a harness limitation. Raise it or make it warn.
- [x] **Model-switch persistence** (verified 2026-12-11): no code path writes
      provider/model into manifest YAML (grep: no ofstream-to-yml in src/ui).
      `/model` persists to the SESSION file (agent_scene handleModelCommand:
      sm.load/save with provider/model metadata), so --continue keeps the
      switch while manifests stay untouched. Decision: session-scoped.
- [ ] `web_search` does not work end to end — needs a real transport
      (SearXNG or a provider API), ranking, and a compact return shape. At
      minimum it must fail loudly instead of returning nothing.
- [ ] Coder agent: shipped as first-class (`manifests/agents/coder`), live model
      ids, scouts on the free tier. Next: real work through it on `sql-master`
      (inkcell example) and fix whatever it trips over.
- [ ] Evals: 4 cases today (`make eval`). Wants a wider suite — protocol
      compliance, tool fidelity, compaction behaviour under load, and a
      before/after regression number per harness change.

## 4. Known-good facts (do not re-derive)

- opencode-go requires `x-opencode-session`; rejects `top_k`; the model window
  is `limit.context`; `OPENCODE_GO_API_KEY` must beat the Zen key.
- Free Go tier: `beam-free` never emits an action (unusable);
  `iceman-contributor-free` works but closes with a thought → needs
  `completion_policy: promote` (now implemented in the stall path).
- Sessions are lazy: no file until a turn writes content. The armed row is
  synthetic and lives in `DashboardState`.
- FPS counts presents, not smoothness. Idle correctly presents little.
- `make test-pill` exists because pill misalignment is a colour-only difference
  that terminal captures cannot show. Same reasoning for `make test-compaction`.

## 5. Frontend backlog (operator steers — NEVER DROP, verify visually)

- [ ] **Chat alt/WIP view clone**: second chat rendering view (operator picked
      the WIP clone direction). Toggle between views; same rows, different
      composition. Calendar-grade, dynamic layout.
- [ ] **Chat context powers**: undo/pop last block, multi-select rows,
      V-line pipe (visual selection → send/pipe), `/ask` on highlighted text.
- [ ] **Artifacts frontend/UX**: browse/preview/diff/export artifacts from the
      TUI (today: files on disk + pi-side tools only).
- [ ] **Infinite 2D context canvas**: spatial graph view of session context
      (nodes = blocks, pan/zoom), per calendar canvas patterns.
- [ ] **Per-page composition overhaul** (Manifests/Tools/Relics/Workflows/
      Settings): Sessions-standard dynamic layout tiers, no squeezed panes,
      no box-corner chrome. Settings options audit done 2026-12-11; page
      composition itself pending.
- [ ] **Relics deep inspector**: live endpoint probe/actions from the detail
      card (health field/dot landed; operations/viewer pending).
- [ ] **Workflows power**: run/manage/inspect beyond canvas viewing;
      ownership visibility landed (standalone vs owned-by, any kind).
- [ ] **Selection animation everywhere**: landed for manifest/session/kind
      lists (120ms bg ease); extend to any remaining list surfaces.

## 6. Platform backlog

- [ ] **Pi harness Phases 1–10 remainder** (~/.pi/agent/OVERHAUL_PLAN.md):
      tool registry tests, command flags/JSON, footer/HUD, compaction guard,
      artifact viewers, agent lifecycle, memory graph, web-search granularity,
      relic registry, config validation. Ask-cards layout polish included.
- [x] **DeepSearch**: --deepsearch entry (10a64a7); diagram render path verified direct + orchestrator mandate strengthened after live skip (a7e8973); full diagram-in-answer compliance re-verify still open (run-2 session lost on tmux kill)
      question; consider `/deepsearch` entry point.
- [ ] **Compaction B1/B2/B3/B4, C3, D, F** (plan_todo steps 11–15).
