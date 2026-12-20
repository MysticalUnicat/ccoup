---
name: wf-propose
description: Write a proposal for a change and have it reviewed, before any code is written. Use when the user wants to propose or plan a change with the proposal workflow.
argument-hint: <idea>
---

Turn this idea into a reviewed proposal: $ARGUMENTS

Write no code. This ends with a proposal for the user to decide on.

1. **Talk.** Read the code involved. Ask the user about what would change the proposal,
   and settle the rest yourself.
2. **Make a worktree.** Choose a short name such as `faster-query`. From the main
   checkout, run `git worktree add .claude/worktrees/<name> -b <name> <main_branch>`,
   with `main_branch` from `.claude/workflow.json`, then enter it with EnterWorktree and its `path`. If it exists already, continue there.
3. **Write** `proposals/<name>/proposal.md`:

       # <title>
       ## Problem
       ## Proposal
       ## Acceptance criteria
       (numbered; each can be checked by a test)
       ## Not included
       ## Open questions

4. **Review.** Run `wf-impact-reviewer` and `wf-quality-reviewer` at the same time, giving
   each only the path of the proposal. Save their replies unchanged as `impact.md` and
   `quality.md` next to it. Commit the three files.
5. **Report** both verdicts, what must be fixed, where the reviewers disagree, and what
   you recommend. Link the proposal.
6. **Iterate.** When the user wants changes, edit the proposal. Run the reviewers again if
   its substance changed, and replace their reports. Commit.

Then stop. To go ahead the user types `/wf-accept <name>`; nothing else counts as
acceptance, and you can't do it for them.
