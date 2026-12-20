---
name: wf-ship
description: Merge a finished change into the main branch, check it, and clean up.
argument-hint: <name>
disable-model-invocation: true
---

The user approved merging `$ARGUMENTS`. A hook has checked it and recorded the commit.

1. If this session is in a worktree, leave it with ExitWorktree and `action: "keep"`.
2. In the main checkout, run:
   `python3 "${CLAUDE_PROJECT_DIR}/.claude/hooks/workflow.py" merge $ARGUMENTS`
   If it refuses, report why and stop. Don't merge another way.
3. Run the `test_command` from `.claude/workflow.json`, still in the main checkout. If it fails, stop and tell the user. Don't undo the merge, and
   keep the worktree and branch.
4. Note the branch of `.claude/worktrees/$ARGUMENTS`, then clean up without force:
   `git worktree remove .claude/worktrees/$ARGUMENTS` and `git branch -d <branch>`.

Report the result. Don't push unless the user asks.
