#!/usr/bin/env python3
"""Check embedded JavaScript syntax with Node.js. Does not emulate WebServer or target APIs."""
from pathlib import Path
import re, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
for name in ['Gateway/CentralWeb.h','RemotePanel/DebugWeb.h','Shared/FirmwarePage.h']:
    for i,js in enumerate(re.findall(r'<script>(.*?)</script>',(root/name).read_text(),re.S)):
        js=re.sub(r'\)HTML"\);h\+=String\(csrf\);h\+=F\(R"HTML\(', '123',js)
        js=js.replace(')HTML";h+=String(csrf);h+=R"HTML(', '123').replace(')HTML";h+=(panelOnly?"1":"0");h+=R"HTML(', '1')
        js=js.replace('\");h+=String(csrf);h+=F(R"HTML(', '123')
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/'web.js';path.write_text(js);subprocess.run(['node','--check',str(path)],check=True)
        print(f'{name} script {i+1}: syntax OK')
