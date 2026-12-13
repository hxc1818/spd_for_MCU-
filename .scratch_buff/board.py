import json, sys, re

f = r'P:\Users\hxc18.DESKTOP-4IDK5BR\.gemini\antigravity\brain\49442fee-7f7f-43dc-accd-3f4d0d7a0157\.system_generated\steps\15\output.txt'
t = open(f, encoding='utf-8').read()
i = t.index('{"messages"')
j = t.rindex('}') + 1
d = json.loads(t[i:j])
pat = sys.argv[1] if len(sys.argv) > 1 else None
for m in d['messages']:
    txt = m['text']
    if pat is None:
        print(m['seq'], m['agent'], len(txt), txt[:160].replace('\n', ' | '))
    elif re.search(pat, txt, re.I):
        print('=' * 70)
        print('#%s %s (%d chars)' % (m['seq'], m['agent'], len(txt)))
        print(txt)
