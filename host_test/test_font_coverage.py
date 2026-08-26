#!/usr/bin/env python3
"""Verify that the shipped UI font covers every Chinese UI character."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
UI_SOURCE = ROOT / "components/ui/src/ui.c"
FONT_SOURCE = ROOT / "components/ui/src/haunted_font.c"


def main() -> None:
    assert FONT_SOURCE.exists(), "dedicated Chinese UI font is missing"
    ui_text = UI_SOURCE.read_text()
    ui_chars = set(re.findall(r"[\u3400-\u9fff]", ui_text))
    ui_non_ascii = {char for char in ui_text if not char.isspace() and ord(char) > 127}
    font_text = FONT_SOURCE.read_text()
    match = re.search(r"HAUNTED_FONT_CODEPOINTS:([^*]+)", font_text)
    assert match, "generated font must publish its covered codepoints"
    font_chars = set(match.group(1).strip())
    missing = sorted(ui_chars - font_chars)
    assert not missing, f"font is missing UI characters: {''.join(missing)}"
    missing_non_ascii = sorted(ui_non_ascii - font_chars)
    assert not missing_non_ascii, (
        f"font is missing UI punctuation/symbols: {''.join(missing_non_ascii)}"
    )
    assert set("吸吹跳金币骨头鬼") <= font_chars
    assert "：" in font_chars
    print(f"font coverage passed: {len(ui_chars)} Chinese characters")


if __name__ == "__main__":
    main()
