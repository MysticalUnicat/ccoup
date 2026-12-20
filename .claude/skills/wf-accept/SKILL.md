---
name: wf-accept
description: Accept a proposal and have it tested, implemented and verified.
argument-hint: <name>
disable-model-invocation: true
---

The user accepted the proposal `$ARGUMENTS`. A hook has recorded it, for the text as it is
now: if `proposal.md` changes, they have to accept it again.

Work in `.claude/worktrees/$ARGUMENTS` (use EnterWorktree with its `path`). You coordinate
and commit; the agents write the code. Wait for each agent before starting the next.

1. **Tests.** Run `wf-test-author` with the path of the proposal. Commit its work and note
   the commit. If a criterion can't be tested, ask the user.
2. **Code.** Run `wf-implementer` with the path of the proposal. Commit its work.
3. **Main.** If the `main_branch` in `.claude/workflow.json` has new commits, merge it into this branch.
4. **Verify.** Run `wf-verifier`, as a new agent each time, with the path of the proposal,
   the tests commit and the full HEAD commit. Save its reply unchanged as
   `proposals/$ARGUMENTS/verification.md` and commit it.
5. **If it is incomplete**, send the problems to `wf-implementer`, or to `wf-test-author`
   when a test is wrong, and go back to 3. After three rounds, stop and ask the user.

When it is complete, tell the user what changed, how it was tested, and anything that
differs from the proposal. Then stop. They type `/wf-ship $ARGUMENTS` to merge it.
