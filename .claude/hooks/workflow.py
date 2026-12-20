#!/usr/bin/env python3
"""Gates for the proposal workflow. Settings are in .claude/workflow.json.

    workflow.py guard          PreToolUse hook: who may edit what
    workflow.py approve        UserPromptExpansion hook: records /wf-accept and /wf-ship
    workflow.py status <slug>  show where a change stands
    workflow.py merge <slug>   fast-forward main to the commit the user approved
"""
import fnmatch
import hashlib
import json
import os
import re
import subprocess
import sys
import time

with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "workflow.json")) as f:
    CONFIG = json.load(f)
MAIN = CONFIG["main_branch"]
APPROVALS = "workflow-approvals"  # in the shared .git directory, so in no branch



class Refused(Exception):
    pass


def matches(path, patterns):
    """Shell-style patterns, where * also matches /."""
    return any(fnmatch.fnmatchcase(path, p) for p in patterns)


def git(cwd, *args, check=True):
    r = subprocess.run(["git", "-C", cwd, *args], capture_output=True, text=True)
    if check and r.returncode:
        raise Refused(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip() if r.returncode == 0 else None


def common_dir(cwd):
    path = git(cwd, "rev-parse", "--path-format=absolute", "--git-common-dir", check=False)
    return os.path.realpath(path) if path else None


def main_root(cwd):
    # The first worktree listed is always the main checkout.
    return git(cwd, "worktree", "list", "--porcelain").splitlines()[0].split(" ", 1)[1]


def worktree(cwd, slug):
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]*", slug):
        raise Refused("Give one change name, such as: faster-query")
    path = os.path.join(main_root(cwd), ".claude", "worktrees", slug)
    if not os.path.exists(os.path.join(path, ".git")):
        raise Refused(f"There is no worktree at {path}")
    return path


def record_path(cwd, slug):
    return os.path.join(common_dir(cwd), APPROVALS, slug + ".json")


def load(cwd, slug):
    try:
        with open(record_path(cwd, slug)) as f:
            return json.load(f)
    except FileNotFoundError:
        return {}


def save(cwd, slug, record):
    path = record_path(cwd, slug)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(record, f, indent=2)


def proposal_file(tree, slug, name):
    return os.path.join(tree, "proposals", slug, name)


def has_proposal(tree, slug):
    return os.path.isdir(os.path.join(tree, "proposals", slug))


def digest(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def accepted(tree, slug):
    """True if the user accepted the proposal exactly as it is now."""
    path = proposal_file(tree, slug, "proposal.md")
    record = load(tree, slug).get("accept")
    return bool(record) and os.path.exists(path) and record["sha256"] == digest(path)


# --- approvals -------------------------------------------------------------

def approve_accept(tree, slug):
    for name in ("proposal.md", "impact.md", "quality.md"):
        if not os.path.exists(proposal_file(tree, slug, name)):
            raise Refused(f"proposals/{slug}/{name} is missing, so there is nothing to accept yet")
    sha = digest(proposal_file(tree, slug, "proposal.md"))
    save(tree, slug, {"accept": {"sha256": sha, "time": time.ctime()}})
    return f"The user accepted proposal {slug}."


def approve_ship(tree, slug):
    if git(tree, "status", "--porcelain"):
        raise Refused(f"{slug} has uncommitted changes")
    head = git(tree, "rev-parse", "HEAD")
    if git(tree, "merge-base", "--is-ancestor", MAIN, "HEAD", check=False) is None:
        raise Refused(f"{MAIN} has moved on: merge it into {slug} and verify again")
    if has_proposal(tree, slug):
        check_verified(tree, slug)
    record = load(tree, slug)
    record["ship"] = {"commit": head, "time": time.ctime()}
    save(tree, slug, record)
    return f"The user approved merging {slug} at {head}."


def check_verified(tree, slug):
    if not accepted(tree, slug):
        raise Refused(f"The proposal was not accepted, or changed since: use /wf-accept {slug}")
    try:
        with open(proposal_file(tree, slug, "verification.md")) as f:
            text = f.read()
    except FileNotFoundError:
        raise Refused("There is no verification.md: the verifier has not finished")
    if not re.search(r"^Verdict: complete$", text, re.M):
        raise Refused("The verifier did not say the change is complete")
    commit = re.search(r"^Commit: ([0-9a-f]{40})$", text, re.M)
    if not commit:
        raise Refused("verification.md does not name the commit that was verified")
    changed = git(tree, "diff", "--name-only", commit[1], "HEAD").splitlines()
    late = [p for p in changed if not p.startswith(f"proposals/{slug}/")]
    if late:
        raise Refused("Changed since it was verified: " + ", ".join(late))


def hook_approve(data):
    action = {"wf-accept": approve_accept, "wf-ship": approve_ship}.get(data["command_name"])
    if not action:
        return
    slug = data.get("command_args", "").strip()
    message = action(worktree(data["cwd"], slug), slug)
    print(json.dumps({"hookSpecificOutput": {
        "hookEventName": "UserPromptExpansion", "additionalContext": message}}))


# --- edits -----------------------------------------------------------------

def hook_guard(data):
    tool = data["tool_input"]
    if data["tool_name"] == "Bash":
        command = tool.get("command", "")
        if (APPROVALS in command or re.search(r"workflow\.py\W+approve", command)
                or re.search(r"claude\b.*/wf-(accept|ship)", command, re.S)):
            raise Refused("Only the user can record approvals, with /wf-accept or /wf-ship.")
        return
    path = tool.get("file_path") or tool.get("notebook_path")
    if path:
        check_edit(data["cwd"], os.path.realpath(path), data.get("agent_type"), data.get("agent_id"))


def check_edit(cwd, path, agent, agent_id):
    common = common_dir(cwd)
    if not common:
        return
    if path.startswith(os.path.join(common, APPROVALS) + os.sep):
        raise Refused("Only the user can record approvals, with /wf-accept or /wf-ship.")

    parent = os.path.dirname(path)
    while not os.path.isdir(parent):
        parent = os.path.dirname(parent)
    tree = git(parent, "rev-parse", "--show-toplevel", check=False)
    if not tree or common_dir(parent) != common:
        return  # not this project
    if git(tree, "check-ignore", "-q", path, check=False) is not None:
        return  # build output, local settings

    if git(tree, "branch", "--show-current") == MAIN:
        raise Refused(f"Don't edit {MAIN}: make the change in a worktree under .claude/worktrees/.")
    slug = os.path.basename(tree)
    if not has_proposal(tree, slug) and not path.startswith(os.path.join(tree, "proposals", slug)):
        return  # a small change, without a proposal

    rel = os.path.relpath(path, os.path.realpath(tree))
    is_notes = rel.startswith(f"proposals/{slug}/")
    is_test = matches(rel, CONFIG["test_paths"])
    if agent in ("wf-test-author", "wf-implementer"):
        if not accepted(tree, slug):
            raise Refused(f"Proposal {slug} is not accepted as it stands. The user has to type "
                          f"/wf-accept {slug} first.")
        if matches(rel, CONFIG["shared_paths"]):
            return
        if agent == "wf-test-author" and not is_test:
            raise Refused(f"The test author only edits tests, not {rel}.")
        if agent == "wf-implementer" and (is_test or is_notes):
            raise Refused(f"The implementer can't edit {rel}. If a test is wrong, say why and stop.")
    elif agent_id:
        raise Refused(f"The agent {agent} only reports; it doesn't edit files here.")
    elif not is_notes:
        raise Refused(f"{slug} has a proposal, so its code is written by wf-test-author and "
                      f"wf-implementer. This session only edits proposals/{slug}/.")


# --- commands --------------------------------------------------------------

def command_status(cwd, slug):
    tree = worktree(cwd, slug)
    if has_proposal(tree, slug):
        print("accepted: ", "yes" if accepted(tree, slug) else "no")
        try:
            check_verified(tree, slug)
            print("verified:  yes")
        except Refused as e:
            print("verified:  no:", e)
    else:
        print("proposal:  none (small change)")
    ship = load(tree, slug).get("ship", {}).get("commit")
    print("to merge: ", "yes" if ship == git(tree, "rev-parse", "HEAD") else "no")


def command_merge(cwd, slug):
    tree, root = worktree(cwd, slug), main_root(cwd)
    commit = load(tree, slug).get("ship", {}).get("commit")
    if not commit or commit != git(tree, "rev-parse", "HEAD"):
        raise Refused(f"The user has not approved this commit: they have to type /wf-ship {slug}")
    if git(root, "branch", "--show-current") != MAIN:
        raise Refused(f"{root} is not on {MAIN}")
    if git(root, "status", "--porcelain", "--untracked-files=no"):
        raise Refused(f"{root} has uncommitted changes")
    git(root, "merge", "--ff-only", commit)
    os.remove(record_path(cwd, slug))
    print(f"{MAIN} is now at {commit}")


def main():
    command, args = (sys.argv[1:2] or [""])[0], sys.argv[2:]
    try:
        if command in ("guard", "approve"):
            data = json.load(sys.stdin)
            (hook_guard if command == "guard" else hook_approve)(data)
        elif command in ("status", "merge") and len(args) == 1:
            (command_status if command == "status" else command_merge)(os.getcwd(), args[0])
        else:
            raise Refused(__doc__)
    except Refused as e:
        print(e, file=sys.stderr)
        return 2
    except Exception as e:  # a broken gate stays shut
        print(f"workflow.py failed: {e!r}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
