---
name: wf-review
description: Walk the user through the code of a finished change, one step at a time, before it is merged. Use when the user wants to review or be shown an implementation from the proposal workflow.
argument-hint: <name>
---

Review the finished change `$ARGUMENTS` together with the user.

The user should end up understanding the code well enough to decide on merging it. You
explain and they judge, so go at their pace: show one step, then stop and wait.

## Prepare

Without a name, list the worktrees in `.claude/worktrees/` that have commits to merge, and
ask which one.

1. Work in `.claude/worktrees/$ARGUMENTS` (use EnterWorktree with its `path`). Run
   `python3 .claude/hooks/workflow.py status $ARGUMENTS` and `git status`. If the change is
   not verified or not committed, say so and ask whether to go on.
2. Read `proposal.md` and `verification.md` in `proposals/$ARGUMENTS/`, and `review.md` if an
   earlier review left one. A small change has no proposal; use its commit messages.
3. Read the whole diff, `git diff <main_branch>...HEAD` with `main_branch` from
   `.claude/workflow.json`, without `proposals/$ARGUMENTS/`. Read the code around it as well,
   so you can explain how it is called.
4. Divide it into steps. A step is one idea that can be understood at once, often across
   several files, and not simply a file. Start where the behaviour starts, such as a
   command or an entry point, and follow it inwards. Put tests with the code they test, and
   mechanical changes together at the end. Every changed file belongs to a step.

If `review.md` names a commit that was reviewed, offer to show only what changed since.

Open with what the change does, its size, and the numbered steps. Say which steps deserve
the most attention and why. Then stop, so the user can start, reorder or skip.

## Walk

For each step, with its number and the total:

- What this part is for, and how it connects to the step before.
- The code that matters, quoted in your reply with `file:line`, since the user may not see
  the output of tools. Quote in pieces, each with its explanation. Show the old code where
  the difference is the point. Say what you leave out.
- Why it is done this way, if that isn't obvious, and which criterion it serves.
- What you doubt: bugs, missed cases, needless complexity, differences from the proposal,
  things that no test covers. Check a doubt in the code, or by running it, before you raise
  it. Don't defend the code, and don't invent problems.

Then stop. Answer questions as long as there are any, and go on when the user says so.

When the user wants something changed, note it and go on; don't fix it during the walk.
Your own doubts count only if the user agrees.

## Finish

List what the user wants changed, and the steps that were skipped. With a proposal, write
this to `proposals/$ARGUMENTS/review.md` and commit it, also when the user stops halfway:

    Reviewed: <full commit that was shown>
    Steps: each one, seen or skipped

    Changes: numbered, with file:line, or "none"

Without a proposal, keep the list in the conversation. Don't create `proposals/$ARGUMENTS/`,
because that turns a small change into one that needs a proposal to merge.

If there is nothing to change, the user can type `/wf-ship $ARGUMENTS`. You can't do it for
them, and "looks good" is not the same.

If there are changes, confirm the list with the user first. Then:

- **It alters what the proposal says:** edit `proposal.md` and commit. The user has to type
  `/wf-accept $ARGUMENTS` again, so stop there.
- **It fits the proposal:** give the list to `wf-test-author` for what a test should show,
  commit, then to `wf-implementer`, and commit. Continue from step 3 of
  `.claude/skills/wf-accept/SKILL.md`, since the change has to be verified again.
- **There is no proposal:** make the changes yourself, run the `test_command` from
  `.claude/workflow.json`, and commit.

Afterwards show the user only what changed since the commit they reviewed, in the same way,
and update `review.md`.
