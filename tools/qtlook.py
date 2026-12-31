#!/usr/bin/env python3
"""Make libFOX-1.6-qtlook.a from libFOX-1.6.a: all of FOX, with every
global symbol weak but FOX's painting (onPaint, draw* functions;
FXPopup::popup, the Qt menus).

A program that redefines FOX functions at link time (xfe's foxhacks.cpp and
moderncontrols.cpp, linked with --allow-multiple-definition) links it first,
whole (-Wl,--whole-archive -lFOX-1.6-qtlook -Wl,--no-whole-archive in
LDFLAGS): fox-made-qt's painting, which is Qt's, then comes before the
program's copies and wins, while its redefinitions of anything else (key
handling, settings files ...) still win over the weak symbols, whatever
the link order (all of FOX is in it, so no plain libFOX member, with
strong copies of what the program replaces, gets linked). Looks are Qt's,
behaviour stays the program's.

usage: qtlook.py libFOX-1.6.a out.a nm objcopy ar c++filt
"""
import os, re, subprocess, sys, tempfile, shutil

lib, out, nm, objcopy, ar, cxxfilt = sys.argv[1:7]

# painting: kept strong; text drawing stays the program's (xfe's
# FXDCWindow::drawText is about fonts, not looks)
KEEP = re.compile(r'^(FX::)?(FX\w+::(onPaint|draw\w*)|FXPopup::popup|FXScrollBar::setPosition)\(')
SKIP = re.compile(r'^(FX::)?(FXDCWindow::draw(Image)?Text|FXDC::)')

tmp = tempfile.mkdtemp(prefix='qtlook')
try:
    subprocess.check_call([ar, 'x', os.path.abspath(lib)], cwd=tmp)
    members = []
    for o in sorted(os.listdir(tmp)):
        if not o.endswith('.o'):
            continue
        p = os.path.join(tmp, o)
        syms = [l.split()[0] for l in subprocess.check_output(
            [nm, '-g', '--defined-only', '--format=posix', p], text=True).splitlines() if l.strip()]
        if not syms:
            continue
        names = subprocess.run([cxxfilt], input='\n'.join(syms), capture_output=True, text=True).stdout.splitlines()
        keep = {s for s, n in zip(syms, names) if KEEP.search(n) and not SKIP.search(n)}
        weak = os.path.join(tmp, o + '.weak')
        with open(weak, 'w') as f:
            f.write('\n'.join(s for s in syms if s not in keep) + '\n')
        subprocess.check_call([objcopy, '--weaken-symbols=' + weak, p, p])
        members.append(p)
    if os.path.exists(out):
        os.remove(out)
    subprocess.check_call([ar, 'rcs', os.path.abspath(out)] + members)
    print('qtlook: %d members' % len(members))
finally:
    shutil.rmtree(tmp)
