# Agent / Contributor Guidance (CLEED)

This repository expects changes to remain **small, testable, and reviewable**.
Use this document as the authoritative guide for how contributions are handled, for both
humans and coding agents. [CONTRIBUTING.md](CONTRIBUTING.md) explains the first steps, and
[doc/AGENTS.md](doc/AGENTS.md) adds rules for the documentation.

## Core commitments

1. **Work in git worktrees.** Every task or issue must live inside its own worktree/branch so that work remains isolated and reviewable.
2. **Always run `pre-commit`.** Before pushing, run the hook suite to format/validate changes alongside the rest of the workflow.
3. **Test the affected surface area.** After pre-commit, execute relevant unit, integration, or system tests for the modified functionality (pre-commit + tests = required).
4. **Prefer root-cause fixes**; avoid shortcuts and keep changes minimal and focused on the underlying problem.
5. **Keep generated artifacts out of commits** (no `build/`, `CMakeFiles/`, `config.log`, etc.).
6. **Document decisions in the PR.** Reference issues and permalinks so reviewers understand the context.
7. **Record every correction which can change a result** in [doc/corrections.rst](doc/corrections.rst), in the same PR: which input, how large, since when, and what to calculate again. [CONTRIBUTING.md](CONTRIBUTING.md#corrections-which-change-results) has the details. Check "since when" in the history and measure the size, do not guess.

## Workflow (required)

### 1) Create a worktree

```bash
git fetch origin
git worktree add -b <type>/<short-name> ../cleed-wt/<short-name> origin/master
cd ../cleed-wt/<short-name>
```

Suggested branch prefixes:

- `fix/...` for bugfixes
- `chore/...` for tooling/docs work
- `feat/...` for user-visible features

### 2) Make commits (Conventional Commits)

Use **Conventional Commits** with a scope where it adds clarity:

```text
<type>(<scope>): <summary>
```

Examples:

- `fix(build): restore clean CMake configure on macOS`
- `chore(ci): add linux+windows build matrix`
- `docs(manual): convert pdf sources to markdown`

Keep commit bodies concise:

- what changed
- why it changed
- how it was tested
- follow-ups or limitations

### 3) Test (required)

Run `pre-commit` (requires `.pre-commit-config.yaml`) before the rest:

```bash
python3 -m pre_commit run --all-files
```

Then run the smallest set of tests (unit, integration, system) which covers the changed
functionality:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Out-of-source builds are preferred. `ctest --test-dir` needs CMake 3.20 or newer.

For packaging-impacting changes:

```bash
cmake --install build
```

If tests don't exist for a modified area, add them when feasible and keep them deterministic.

### 4) Open a PR via `gh` (required)

Ensure the correct GitHub user is active:

```bash
gh auth status
```

Push and open a PR:

```bash
git push -u origin HEAD
gh pr create --fill
```

PR descriptions must cover:

- **Problem statement** + motivation
- **Solution summary**
- **Testing performed** (commands + platforms)
- **Links**: related issues, and GitHub **permalinks** for key code references
- **Follow-ups** (if any) as checkboxes

#### Multi-line `gh` bodies (avoid literal `\\n`)

When using the GitHub CLI, prefer passing multi-line content via a file. Shell quoting can easily turn newlines into literal `\\n`, or break on braces/quotes.

Use `--body-file` / `--title` with a here-doc:

```bash
cat <<'EOF' > /tmp/pr-body.md
## Summary
- ...

## Testing
- ...
EOF

gh pr create --title "fix(latt): ..." --body-file /tmp/pr-body.md
gh pr comment 22 --body-file /tmp/pr-body.md
```

For small one-liners, `--body "..."` is fine, but prefer `--body-file` for anything with formatting.

### 5) Keep issues actionable

Include these in issues:

- environment (OS/toolchain versions)
- reproduction steps
- expected vs actual behavior
- logs/errors
- proposed fix direction (if known)

## Repository hygiene

- Do not commit build directories (`build/`, `CMakeFiles/`) or configure outputs (`config.status`, `config.log`).
- Prefer adding missing ignores over checking in generated content.
- Keep formatting aligned with adjacent code; avoid sweeping refactors in one PR.

## Documentation (reStructuredText)

- The Sphinx sources under `doc/` are `*.rst` (reStructuredText), not Markdown; whitespace/indentation and blank lines are part of the syntax.
- Prefer `.. toctree::` navigation over `.. include::` so pages are addressable and cross-references behave predictably.
- Avoid tabs; use spaces (tabs can create accidental block quotes / unexpected indentation).
- See `skills/restructured-text/SKILL.md` for repo-specific conventions and common pitfalls.
- For schematic structure figures (SVGs) tied to examples, see `skills/structure-figures/SKILL.md`.

## Suggested escalation path

For large initiatives (Qt6 migration, NR removal, packaging automation), split work into:

```text
investigation → tests (lock behavior) → refactor/replace → CI verification → packaging/release
```
