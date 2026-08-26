#!/usr/bin/env python3
"""Compile and run the real UI feedback planner contract."""

from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "components/ui/src/ui_feedback.c"
HEADER = ROOT / "components/ui/include/haunted/ui_feedback.h"
TEST = ROOT / "host_test/test_ui_feedback.c"


def main() -> None:
    assert SOURCE.exists(), "UI feedback planner implementation is missing"
    assert HEADER.exists(), "UI feedback planner API is missing"
    with tempfile.TemporaryDirectory() as temp:
        executable = Path(temp) / "test_ui_feedback"
        subprocess.run(
            [
                "cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                "-I", str(ROOT / "components/ui/include"),
                "-I", str(ROOT / "components/game/include"),
                str(TEST), str(SOURCE), "-o", str(executable),
            ],
            check=True,
        )
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
