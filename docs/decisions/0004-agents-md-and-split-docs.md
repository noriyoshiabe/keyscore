# 0004. Use AGENTS.md as the entry point and split the documents

Status: accepted.
Date: 2026-10-27.

## Context

AI agents do much of the work in this repository.
They need the design and the rules in every session.
People need the same information, and it must not drift between copies.

## Decision

- `AGENTS.md` is the entry file for agents.
  It holds only `@` references to other documents and the work steps.
- The content lives in separate documents: `README.md`, `docs/design.md`, `docs/roadmap.md`, `docs/coding-rules.md`, `docs/writing-rules.md` and `docs/decisions/`.
- Documents are in English.
  Discussion with the maintainer can be in any language.

## Alternatives

- `CLAUDE.md`.
  It works only with one tool.
  Claude Code also reads `AGENTS.md`.
- One large agent file.
  It would copy facts from the README and the design, and the copies would drift.

## Consequences

- Each fact has one home, and both people and agents read it there.
- An agent loads every referenced document, so the documents should stay short.
