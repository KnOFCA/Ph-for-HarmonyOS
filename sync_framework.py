"""Apply the upstream template delta without replacing local project files."""
from pathlib import Path
import os
import subprocess

os.chdir(Path(__file__).resolve().parent)
framework = Path("external/framework")
revision = Path(".framework-revision")


def upstream(*args):
    return subprocess.check_output(["git", "-C", framework, *args])


if not Path(".git").exists() or not (framework / ".git").exists():
    raise SystemExit("Initialize the framework submodule first.")
base = revision.read_text(encoding="ascii").strip()
head = upstream("rev-parse", "HEAD").decode().strip()
if base == head:
    print("Framework already synchronized:", head)
    raise SystemExit(0)

patch = upstream("diff", "--binary", "--no-renames", base, head, "--")
if patch:
    # git apply checks the entire patch before changing the worktree.
    subprocess.run(["git", "apply", "--check", "-"], input=patch, check=True)
    subprocess.run(["git", "apply", "-"], input=patch, check=True)
revision.write_text(head + "\n", encoding="ascii")
print("Review framework changes before staging:", base, "->", head)
