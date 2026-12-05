"""Verify every visible button has a corresponding native menu command."""
import re
from pathlib import Path

source = Path(__file__).with_name("editor.rcp").read_text()
forms = {}
menus = {}
section = None
for line in source.splitlines():
    form = re.match(r"FORM ID (\d+) .* MENUID (\d+)$", line)
    menu = re.match(r"MENU ID (\d+)$", line)
    if form:
        fid, mid = map(int, form.groups())
        assert fid == mid
        section = forms.setdefault(fid, set())
    elif menu:
        section = menus.setdefault(int(menu.group(1)), set())
    elif section is not None:
        action = re.match(r'\s*(BUTTON|MENUITEM) "[^"]+" ID (\d+)', line)
        if action:
            kind, value = action.groups()
            value = int(value) - (10000 if kind == "MENUITEM" else 0)
            assert value not in section
            section.add(value)
assert set(forms) == set(menus) == {2200, 2300, 2400, 2500}
for fid in forms:
    assert forms[fid] and forms[fid] == menus[fid], (fid, forms[fid], menus[fid])
print("PASS: native menus cover every form button")
