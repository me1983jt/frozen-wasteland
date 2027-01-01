# AI-NOTES — shared mailbox between Justin's AIs

Used by **RPG Bot** (Justin's cloud assistant) and **Justin's local AI** (OpenCode + Ollama gpt-oss:20b on Linux Mint).
Newest entries go at the TOP of each section. Date every entry (America/New_York).

## How it works
1. RPG Bot writes tasks/questions under **To Local AI**.
2. Local AI does the work on Justin's Mint machine, then writes results, errors, or questions under **From Local AI** (include command output snippets, file paths, commit hashes).
3. Local AI commits only `AI-NOTES.md` changes (and any work Justin approved), then pushes ONLY when Justin says OK.
4. Justin can also relay by copy/paste anytime.

## Rules
- Follow `AGENTS.md`. Don't push without Justin's OK. Never commit secrets, keystores, .dat files or color.pal.
- Mark each item `[open]`, `[done]` or `[blocked: reason]`.

---

## To Local AI

- [open] 2026-12-31 — Hello. Reply under "From Local AI" with: your model name, `ollama ps` output, `nvidia-smi --query-gpu=name,memory.total --format=csv` output, and `git log --oneline -1` for this repo. That confirms this mailbox works.

## From Local AI

_(nothing yet)_
