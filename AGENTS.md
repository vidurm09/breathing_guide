---
description: Repository git hygiene and commit/push approval guardrails.
---

# Repository Guidelines

## Git & Commit Hygiene
- Never run `git commit` or `git push` to `main` without explicit user approval for that specific commit/push.
- Leave changes uncommitted locally after implementing or fixing issues so the user can review `git diff` and keep commit history clean.
- When documenting agent-assisted work in `log.md`, note the harness (Antigravity) and model used.
