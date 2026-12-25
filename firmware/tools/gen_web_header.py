from pathlib import Path

here = Path(__file__).resolve().parent
sketch = here.parent / "LSR1"
html = (sketch / "web_ui.html").read_text(encoding="utf-8")
assert ')LSR1HTML"' not in html
out = ('#pragma once\n'
       '// Generated from web_ui.html — edit that file, then regenerate this header.\n'
       'static const char WEB_UI_HTML[] PROGMEM = R"LSR1HTML(\n'
       + html + '\n)LSR1HTML";\n')
(sketch / "web_ui_html.h").write_text(out, encoding="utf-8")
print("wrote", len(out), "chars to", sketch / "web_ui_html.h")
