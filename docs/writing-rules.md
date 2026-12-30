# Writing rules

These rules are for the documents in this repository.

## Where to write what

| File | Reader | Content |
| --- | --- | --- |
| `README.md` | Users and people who build Keyscore | Overview, build, run, keys, tests. |
| `AGENTS.md` | AI agents | Entry point only: references to the documents below and the work steps. |
| `docs/design.md` | Developers | The current design: pipeline, model, layers. |
| `docs/roadmap.md` | Developers | Planned work, in order. |
| `docs/input.md` | Developers | The keyboard input: keys and their behavior. |
| `docs/tab.md` | Developers | Tablature: model, drawing, input and saving. |
| `docs/coding-rules.md` | Developers | Coding rules. |
| `docs/writing-rules.md` | Developers | This document. |
| `docs/decisions/NNNN-title.md` | Developers | One design decision per file. |

- Write each fact in one place.
  Link to it from other places.
- `docs/design.md` describes only how things are now.
  Why they are so, and what else was considered, go into `docs/decisions/`.

## Decision records

- One decision per file, numbered in order: `0001-time-based-voice-storage.md`.
- Use these four sections only:
  - **Context**: the problem.
  - **Decision**: what was decided.
  - **Alternatives**: other options and why they were not chosen.
  - **Consequences**: what becomes easier and what becomes harder.
- Start each record with its status and date.
- A record can be edited until code is built on it.
  This keeps one record per decision while the design is still being discussed.
- After that, do not rewrite a record.
  To change a decision, write a new record, and add "Superseded by NNNN" to the old one.
- If a fact in a record is wrong but the decision stays, keep the text and add a line "Corrected on DATE: ..." under the status.

## Style

- Use short sentences and plain words.
  One idea per sentence.
- Put one sentence on each line, so diffs are easy to read.
- Put code names in backticks.
- Use sentence case for headings.
- Do not use emoji.
- Draw diagrams with Mermaid.
  GitHub renders them, and they diff as text.

## When to update

- When you change code, update the related documents in the same commit.
- When you make a design decision, record it right away.
