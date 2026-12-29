#!/usr/bin/env python3
"""Printable PDFs of the project pages, linked from the button at the top of each page.

    python3 scripts/project-pdf/build.py

Reads every projects/<slug>.md that has `pdf:` in its front matter and writes that file under
public/. Rerun it after editing a project page. Needs pandoc and tectonic.
"""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
SITE = 'https://encs4101.birzeit.me'

TEMPLATE = r"""\documentclass[10pt,a4paper]{scrartcl}
\usepackage[margin=2cm,includefoot]{geometry}
\RedeclareSectionCommand[beforeskip=10pt,afterskip=2pt]{section}
\usepackage[T1]{fontenc}
\usepackage{lmodern,microtype,graphicx,booktabs,array,longtable,calc,enumitem,amsmath}
\usepackage[dvipsnames]{xcolor}
\usepackage[colorlinks=true,urlcolor=blue!60!black,linkcolor=blue!60!black]{hyperref}
\hypersetup{pdftitle={<<TITLE>>},pdfsubject={ENCS4101 Embedded Systems Laboratory}}
\providecommand{\tightlist}{\setlength{\itemsep}{2pt}\setlength{\parskip}{0pt}}
\renewcommand{\arraystretch}{1.15}
\setlength{\LTpre}{4pt}\setlength{\LTpost}{4pt}
\setcounter{secnumdepth}{0}
\setlength{\parindent}{0pt}
\setlength{\parskip}{6pt}
\begin{document}
\includegraphics[height=1.3cm]{birzeit-logo.png}\hfill
\begin{minipage}[b]{.55\textwidth}\raggedleft\small Department of Electrical \& Computer Engineering\\
ENCS4101 -- Embedded Systems Laboratory\end{minipage}

\vspace{0.3cm}
{\Huge\bfseries\raggedright <<TITLE>>\par}
\vspace{0.3cm}

<<BODY>>
\end{document}
"""


def build(page: Path):
    text = page.read_text()
    _, front, body = text.split('---\n', 2)
    field = lambda k: (re.search(rf'^{k}: "(.+)"$', front, re.M) or [None, None])[1]
    if not field('pdf'):
        return
    body = re.sub(r'^# .+\n', '', body.lstrip(), count=1)                # The title is in the template
    body = re.sub(r'\]\((/[^)]*)\)', rf']({SITE}\1)', body)              # Site links work from the PDF
    body = body.replace('°', r'$^\circ$')
    tex = subprocess.run(['pandoc', '--from', 'markdown', '--to', 'latex', '--shift-heading-level-by=-1'],
                         input=body, capture_output=True, text=True, check=True).stdout
    out = ROOT / 'public' / field('pdf').lstrip('/')
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        (tmp / 'main.tex').write_text(TEMPLATE.replace('<<TITLE>>', field('title')).replace('<<BODY>>', tex))
        shutil.copy(HERE / 'birzeit-logo.png', tmp)
        r = subprocess.run(['tectonic', '-X', 'compile', '--keep-logs', 'main.tex'], cwd=tmp, capture_output=True, text=True)
        if r.returncode:
            sys.exit(f'{page.name}: tectonic failed\n{r.stderr[-3000:]}')
        missing = set(re.findall(r'Missing character: There is no (.) ', (tmp / 'main.log').read_text(errors='ignore')))
        if missing:
            print(f'{page.name}: missing glyphs: {" ".join(sorted(missing))}')
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(tmp / 'main.pdf', out)
    print(out.relative_to(ROOT))


for p in sorted((ROOT / 'projects').glob('*.md')):
    build(p)
