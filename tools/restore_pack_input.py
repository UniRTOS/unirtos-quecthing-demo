"""Undo the fixed unsigned SDK's configure-time rewrite of its tracked pack input."""
from pathlib import Path
import os
import subprocess
import sys
from tempfile import NamedTemporaryFile, TemporaryDirectory


def restore(sdk, config, build, bin_dir):
    relative = config.relative_to(sdk).as_posix()
    original = subprocess.check_output(["git", "-C", str(sdk), "cat-file", "--filters", "HEAD:" + relative])
    if config.read_bytes() == original:
        return
    with TemporaryDirectory() as temp:
        source = Path(temp) / config.name
        expected = Path(temp) / "fixed.json"
        source.write_bytes(original)
        fixer = sdk / "qos_tools/python/sec_paths_fix.py"
        subprocess.run([sys.executable, str(fixer), str(source), str(expected), build, bin_dir],
                       check=True, stdout=subprocess.DEVNULL)
        if config.read_bytes() != expected.read_bytes():
            raise RuntimeError("Unexpected local changes to " + str(config) + ". Review this file before building.")
    with NamedTemporaryFile(dir=config.parent, delete=False) as fp:
        fp.write(original)
        saved = Path(fp.name)
    try:
        os.replace(saved, config)
    finally:
        saved.unlink(missing_ok=True)


if __name__ == "__main__":
    restore(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3], sys.argv[4])
