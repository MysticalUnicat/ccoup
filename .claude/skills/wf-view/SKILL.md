---
name: wf-view
description: Show a proposal from the proposal workflow, with its reviews and where it stands. Use when the user wants to see, read or list proposals.
argument-hint: "[name]"
---

Show the user this proposal: $ARGUMENTS

Change nothing, and stay in the directory you are in. Paths here start at the main
checkout, which is the first entry of `git worktree list`.

**Find it.** An open proposal is `.claude/worktrees/<name>/proposals/<name>/`. A merged one
is `proposals/<name>/`. Each worktree also has copies of merged proposals; ignore those.

**Without a name**, list the open proposals: name, title, and stage, which is one of:
proposed, accepted, verified, approved to merge. Then name the merged ones. Stop there.

**With a name**, read everything in its directory, and for an open one run
`python3 .claude/hooks/workflow.py status <name>`. Put all of this in your reply, since
the user may not see the output of tools:

1. **Where it stands**, in a line: its stage, and what stops it if the status names
   something.
2. **In short**: the problem and what would change, in a few sentences.
3. **The proposal**: the text of `proposal.md`, complete and unchanged. The user accepts
   this text, not your summary of it.
4. **The reviews**: both verdicts, and each "must fix" with whether the text above
   has dealt with it. Check that against the text. Mention a "consider" only if it matters
   for the decision. If there is a `verification.md`, give its verdict and problems too.
5. **To decide**: the open questions, and anything you see that the reviews missed. Say so
   if there is nothing.

End with the path of `proposal.md` and what the user can type next: `/wf-accept <name>` if
it is not accepted, `/wf-review <name>` if it is verified.

Then answer questions about it, from the code and not only from the proposal. If the user
wants the proposal changed, continue at "Iterate" in `.claude/skills/wf-propose/SKILL.md`.
