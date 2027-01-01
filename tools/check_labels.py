"""Find gotos in the generated C++ whose label is not in the same function. usage: check_labels.py <generated dir>"""
import glob, re, sys, bisect
fn = re.compile(r'^DEFINE_REX_FUNC\((\w+)\)'); bad = {}; starts = []
for p in glob.glob(sys.argv[1] + '/*recomp*.cpp'):
    name = None
    for line in open(p, encoding='utf8'):
        m = fn.match(line)
        if m:
            name = m[1]; labels = set(); gotos = set()
            if name.startswith('sub_'): starts.append(int(name[4:], 16))
        elif name and line.startswith('}'):
            miss = gotos - labels
            if miss: bad[name] = sorted(miss)
            name = None
        elif name:
            m = re.match(r'^\s*(loc_[0-9A-F]+):', line)
            if m: labels.add(m[1])
            gotos.update(re.findall(r'goto (loc_[0-9A-F]+)', line))
starts.sort()
for n, ms in sorted(bad.items()):
    print(n, len(ms), 'missing')
    own = {}
    for m in ms:
        a = int(m[4:], 16); i = bisect.bisect_right(starts, a) - 1
        own.setdefault('%08X..%08X' % (starts[i], starts[i+1]), []).append('%08X' % a)
    for k, v in own.items(): print('   in', k, ':', ' '.join(v[:12]), '...' if len(v) > 12 else '')
print(len(bad), 'functions with outside labels')
