"""Prepare the project's isolated UniRTOS CLI manifest cache."""
from pathlib import Path
import subprocess
import sys
from xml.etree import ElementTree as ET


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True).strip()


def write_manifest(registry, entry, url, revision):
    fetch, name = url.rsplit("/", 1)
    doc = ET.Element("manifest")
    ET.SubElement(doc, "remote", name="source", fetch=fetch)
    ET.SubElement(doc, "project", name=name, path=".", remote="source", revision=revision)
    path = registry / entry / "default.xml"
    path.parent.mkdir(parents=True, exist_ok=True)
    ET.ElementTree(doc).write(path, encoding="utf-8", xml_declaration=True)


def register(root, component, commit):
    sdk = root / "sdk/v1.0.15"
    registry = root / "quecthing-manifests"
    registry.mkdir(exist_ok=True)
    if not (registry / ".git").is_dir():
        git(registry, "init", "-q", "-b", "main")
    write_manifest(registry, "v1.0.15", git(sdk, "remote", "get-url", "origin"), commit)
    url = component.as_uri()
    revision = "v0.1.0"
    if (component / ".git").exists():
        urls = git(component, "remote").splitlines()
        if "origin" in urls:
            url = git(component, "remote", "get-url", "origin")
        revision = git(component, "rev-parse", "HEAD")
    write_manifest(registry, "unirtos-quecthing/v0.1.0", url, revision)
    files = ["v1.0.15/default.xml", "unirtos-quecthing/v0.1.0/default.xml"]
    git(registry, "add", "--", *files)
    changed = subprocess.run(["git", "-C", str(registry), "diff", "--cached", "--quiet", "--", *files])
    if changed.returncode == 1:
        git(registry, "-c", "user.name=UniRTOS local setup", "-c", "user.email=setup@localhost",
            "-c", "commit.gpgSign=false", "commit", "-qm", "Register local QuecThing dependencies", "--", *files)
    else:
        changed.check_returncode()
    for kind in ("sdk", "libraries"):
        cache = root / kind / "manifests"
        if not (cache / ".git").is_dir():
            git(root, "clone", "--quiet", "--local", str(registry), str(cache))
        # Git resolves this from inside the clone. It stays valid if the work tree moves.
        git(cache, "remote", "set-url", "origin", "../../quecthing-manifests")
    (sdk / "version.txt").write_text("1.0.15\n", encoding="ascii")


if __name__ == "__main__":
    register(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3])
