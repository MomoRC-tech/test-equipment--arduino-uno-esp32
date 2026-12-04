# Repository work instructions

## Scope and starting point

MoBench-Uno: a generic, AI-controllable bench test box (Arduino Uno with RS-232 port 1 and relays in the housing on one USB cable; the port-2 USB–RS-232 adapter and the Bluetooth stick stand alone in PC ports). Read README.md, docs/open-items.md and only the files the task needs. Check repository status and preserve unrelated edits.

Ask the owner for each hardware decision (part choice, circuit option, wiring choice) separately; present the options with a recommendation, then record the answer on its owning page. A listed open item or a recommendation is not implementation approval. If one option is clearly best, decide and record it.

### One writer at a time

Several agents (Claude, ChatGPT/Codex) work on this repository. Before the first edit: `git fetch origin`; if the checkout is behind `origin/main`, fast-forward it. If it has commits or changes that are not part of this task, stop and report. Finish every task with a push to `main`.

---

## Engineering rules

- Base technical claims on a source or measurement; say plainly when something is an estimate.
- The Uno owns RS-232 port 1 and the relays. Bluetooth runs on a USB stick through the Windows stack. See [hardware](docs/hardware.md#architecture).
- Identify devices by ID command or USB VID/PID/serial, never by COM number.
- Reuse code from the [Becker bench fixture](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/tree/main/firmware/uno_bench) where it fits; check file-level licenses before copying third-party code. This repository is Apache-2.0.
- CAD: the housing is built in **Fusion 360**. Use the `momorc-fdm-cad-design` and `momorc-fusion360-workflow` skills from `MomoRC-tech/Momos-AI-Skills-and-plugins`; check they are installed before any CAD edit. Keep the editable `.f3d` archive and the STL/3MF exports in `cad/` at the same revision. Save and verify the source before exporting print meshes.

---

## Small increments and verification

- One behaviour change per increment. Logic changes get a regression test (`tools/` tests run without hardware).
- Distinguish unit tests, live bench checks and physical acceptance. State what was not tested.
- Documentation-only changes: check consistency, links and anchors; no builds or device tests.

---

## Writing style and page layout

Write for a person building or using the box. Bullets and tables over paragraphs. Each fact has one owning page; link elsewhere. Open questions live only in docs/open-items.md. No decision narratives; record the current selection.

| Element | Form |
| --- | --- |
| Title | `# <icon> Title`, preceded by `<a id="top"></a>` |
| Breadcrumb | `🏠 [Overview](…) › <category icon> Category › **Page**` |
| Status | One `> [!NOTE]` box with **Status:** |
| H2 sections | `## 1. <icon> Title`, preceded by a stable `<a id="short-slug"></a>`; link to that id |
| Separators | `---` between H2 sections |
| Alerts | `[!TIP]` current selection, `[!IMPORTANT]` must-not-miss step, `[!WARNING]` hazards only, one per hazard |
| Footer | `<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](…)</kbd>` |

Use tables for pin maps and parts, task lists for checklists, Mermaid for signal and power flow, code blocks with a language tag.

Owning pages: README (goal, scope, status, where to start), docs/hardware.md (architecture, parts, wiring, housing), docs/manual.md (use of the box and the host tool), docs/howto/ (step-by-step guides), docs/open-items.md (open decisions).

---

## Preservation and delivery

> [!IMPORTANT]
> This repository is public. Never commit credentials, home SSIDs, private IPs or private datasets.

1. Review `git status --short` and `git diff`; `git diff --check` must be clean.
2. Stage the task's paths only, never `git add -A` or `git add .`.
3. Commit: imperative subject ≤ 72 characters, blank line, what changed, why and what was verified. English. Add the co-author line your tool requires.
4. `git fetch origin`; rebase onto `origin/main` only if the new commits touch other files, otherwise stop and report.
5. `git push origin HEAD:main`. No side branches, no force push, no amending pushed commits, no `--no-verify`, no bare `git stash`.
