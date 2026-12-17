"""Run after tools/patchsim/replay/build.bat. Mutate copies only, never the installed game."""
from pathlib import Path
import re
import sys

tools = Path(__file__).resolve().parents[1] / "tools"
sys.path[:0] = [str(tools / "patchsim"), str(tools / "patchcheck")]
import mutate
from gensig import Scanner


def check():
    # Repeated glide calls exposed an overlap bug in the signature generator.
    scanner = Scanner.__new__(Scanner)
    scanner.d = b"ABABAB"
    scanner.ranges = [(0, len(scanner.d))]
    assert scanner.count(re.compile(b"ABAB")) == [0, 2]

    base, features = mutate.run(mutate.DATA, "airtime", features=True)
    assert features and all(features.values()), features
    assert all(v["state"] == "found" for v in base.values())
    # Change just the rel32 operand. A signature match alone would accept this.
    for call, affected in (("glide", set(features)), ("gate3", {"travel"}), ("jumpSkill", {"airJump"}),
                           ("submitPose", {"pose", "gear", "tricks"})):
        rva = base[call]["value"] + 1
        data = mutate.byte_edits([(rva, mutate.DATA[mutate.file_off(rva)] ^ 1)])
        values, after = mutate.run(data, "airtime", features=True)
        assert values[call]["state"] == "missing", call
        assert {k for k in after if not after[k]} == affected, after

    # A resized query must stop the entire movement hook group.
    data = mutate.byte_edits([(base["first"]["value"] - 11, 0xb0)])
    _, after = mutate.run(data, "airtime", features=True)
    assert not any(after.values()), after
    print("Air Time overlap, redirected calls, feature dependencies and row size passed")


if __name__ == "__main__":
    try:
        check()
    finally:
        Path(mutate.TMP).unlink(missing_ok=True)
