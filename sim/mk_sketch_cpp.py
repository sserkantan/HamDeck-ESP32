# Emulates what the Arduino IDE does to a sketch: adds #include <Arduino.h> and inserts prototypes
# for every function just before the first function definition.
import re, sys
import re as _re, sys as _sys
_src_check = open(_sys.argv[1], encoding='utf-8').read()
for _m in _re.finditer(r'^[ \t]*extern[ \t]+"C"[ \t]+(?!\{)', _src_check, _re.M):
    _sys.stderr.write('mk_sketch_cpp: extern "C" without braces at line %d: the Arduino builder breaks on it\n' % (_src_check.count('\n', 0, _m.start()) + 1)); _sys.exit(1)
src = open(sys.argv[1], encoding='utf-8').read().split('\n'); text = '\n'.join(src)
KEY = ('if', 'for', 'while', 'switch', 'else', 'return', 'struct', 'class', 'enum', 'typedef', 'namespace', 'do', 'union', 'extern', 'template', 'using')
protos = []; first = None
for i, l in enumerate(src):
    if not l or l[0] in ' \t#/{}' or not l.rstrip().endswith('{'): continue
    m = re.match(r'^([A-Za-z_][\w:<>\*&\s,]*?[\s\*&])([A-Za-z_]\w*)\s*\((.*)\)\s*(const)?\s*\{\s*$', l)
    if not m or l.split('(')[0].split()[0] in KEY or '=' in l.split('(')[0] or '::' in m.group(2) + m.group(1).split()[-1]: continue
    if first is None: first = i
    # Arduino (ctags) does not generate a prototype for a function the sketch already declares itself
    if re.search(r'^[A-Za-z_][\w:<>\*&\s,]*?[\s\*&]' + re.escape(m.group(2)) + r'\s*\([^;{]*\)\s*;', text, re.M): continue
    protos.append(l[:l.rindex('{')].rstrip() + ';')
out = ['#include <Arduino.h>', '#line 1 "sketch.ino"'] + src[:first] + protos + ['#line %d "sketch.ino"' % (first + 1)] + src[first:]
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(out))
print(len(protos), 'prototypes; first function at line', first + 1)
