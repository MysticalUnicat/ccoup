# Ccoup

See `README.md` for what this is and how to build and test it.

## Workflow

- Make each requested change on its own branch, in its own git worktree under
  `.claude/worktrees/`. Don't edit or commit directly on `master`.
- Commit on the branch, then say what changed and how it was tested.
- Merge into `master` only after the user says they are happy with the result.
- After merging, check that `master` builds and passes its tests, then remove the
  merged worktree and branch. Use `git worktree remove` and `git branch -d`
  without force, so nothing uncommitted or unmerged is lost.
