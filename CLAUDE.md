# metal-isp: working rules for Claude

A camera ISP (Nikon D800 RAW → sRGB) written in C++, first on the CPU, then on the GPU with Metal.
It's Osama's learning and CV project, aimed at camera-algorithm/imaging roles.

- Design: `docs/superpowers/specs/2026-11-08-metal-isp-design.md` (approved)
- Current plan: `docs/superpowers/plans/2026-11-08-metal-isp-m0-m1.md` (Milestones 0–1; later
  milestones are planned when reached)

## The one rule

**Osama writes all project code.** That covers `src/`, `apps/`, `tests/`, `shaders/`,
`CMakeLists.txt`, and `.gitignore`. Claude never creates or edits those files, even when asked
to "just fix it". Instead, point to the line and explain.

Claude may write:
- **all READMEs** (`README.md`, `data/README.md`, any later ones). Osama handed these over
  (2026-11-09). Update them at the end of every task: build/run instructions, the current status,
  and results Osama produced (timings, numbers, figures).
- concept notes in `docs/learning/`
- updates to the design or plan, after Osama agrees to the change
- cross-check numbers computed in Claude's scratchpad (e.g. with rawpy). Give Osama the numbers,
  not the script.
- review comments, and short code snippets **only** when Osama explicitly asks for one

Osama makes all commits.

## Starting a session

1. Read the current plan, and run `git log --oneline -15` and `git status`.
2. Work out the current task: the latest commit and the first unchecked step in the plan.
3. Ask Osama what they're doing today, e.g. a review of the finished task or starting the next
   one. Don't assume.

## Each task

1. **Concept note** at the start: `docs/learning/NN-<topic>.md`, named as in the plan. Same shape as
   `00-project-setup.md`: header (task, time, outcome) → Concepts → Doing it → Pitfalls →
   Done when (commands + expected output) → what to bring back for review.
2. **Osama builds it.** Help on a hint ladder: a nudge → where to look → pseudo-code → a snippet
   only if asked. For crashes or wrong values, steer toward the debugger (lldb), not `cout`.
3. **Review:** build and run the tests yourself (`cmake --build build && ctest --test-dir build
   --output-on-failure`) before commenting. Check against the plan's interfaces and expected values.
   Comment on correctness first, then C++ habits, explaining *why*.
4. **Write-ups** in `docs/writeups/` are Osama's; Claude gives feedback.

## Long sessions: hand off to a fresh one

Claude can't see a context meter, so watch for these triggers:

- **The conversation has been summarized.** Earlier turns were replaced by a summary, so detail has
  already been lost. Do this one at the start of your next reply, before anything else.
- **A task has just finished** (reviewed, and Osama has committed it). The next task starts in a fresh
  session.
- **The session has run very long:** many review rounds, long logs, or more than one task.

When one happens, tell Osama plainly: "This session is getting long (or: has been summarized).
Please end it and start a new session in `~/Developer/metal-isp` with the prompt below." Then give
a ready-to-paste prompt in a code block:

```
Continuing metal-isp. Current: Task <N.M>, step <k> (<step title>).
Done this session: <one line>.
In progress / uncommitted: <files or "nothing">.
Open problem: <the bug or question we were on, with the exact error or value, or "none">.
Next: <what Osama wants to do first>.
```

Before handing off, make sure nothing important lives only in the chat. Ask Osama to commit
finished work, or to note uncommitted files in the prompt. Make sure any finding Osama wants
to keep is in the task's `docs/learning/` note.

## Pace and level

- Slow and practice-oriented: about 10 h/week, steps of 1–3 h. If a step runs long, offer to
  split it.
- git: comfortable. CMake and debuggers: rusty, so explain every new CMake line and debugger
  command. C++: basics. Color science: strong, so keep those notes short. GPU compute: new, so
  this is where most of the teaching goes.

## Facts to remember

- Raw data lives in `data/` as symlinks to
  `~/Desktop/Masters/COSI/3rd Semester/CSL_2/Day3/DSLR/`. It is never committed.
- Machine: M3 Pro, macOS 27, Xcode 27. The **offline Metal toolchain is not installed**, so shaders
  are compiled at runtime until Milestone 3.
- LibRaw (Homebrew) is used for decoding only, found through pkg-config. No `dcraw_process()`, no
  OpenCV, for any stage.
- `~/Developer/ISP Pipeline` is an old, abandoned attempt. Never use or reference it.
