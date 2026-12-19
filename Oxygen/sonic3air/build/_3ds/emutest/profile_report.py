# Reads a sampling profile from the patched Azahar (AZAHAR_PC_SAMPLE, see bench.sh) and prints the functions of the 3DS
# build that took the most time on the main core, with their most frequent callers.
# Usage: profile_report.py <symbols> <samples> [count]
#   <symbols>: arm-none-eabi-nm -n -C -S build/sonic3air.elf (in the devkitARM docker image) > symbols.txt
#   Callers come from the link register, which some functions (like memset) use for other things: take them with a pinch of salt.
import bisect,collections,sys
syms=[]
for l in open(sys.argv[1]):
    import re
    m=re.match(r'([0-9a-f]{8}) ([0-9a-f]{8} )?([tTwW]) (.*)$', l.rstrip('\n'))
    if m: syms.append((int(m.group(1),16), int(m.group(2),16) if m.group(2) else 0, m.group(4)))
syms.sort(); addrs=[s[0] for s in syms]
def name(a):
    i=bisect.bisect_right(addrs,a)-1
    if i<0: return '?'
    s=syms[i]
    if s[1] and a>=s[0]+s[1]: return '(outside app code)' if a>0x00800000 or a<0x100000 else '?%x'%a
    return s[2]
tot=0; byfn=collections.Counter(); bycaller=collections.defaultdict(collections.Counter)
for l in open(sys.argv[2]):
    pc,lr,n=l.split(); pc=int(pc,16); lr=int(lr,16); n=int(n)
    tot+=n; f=name(pc); byfn[f]+=n; bycaller[f][name(lr)]+=n
idle=sum(v for k,v in byfn.items() if k.startswith('(outside') or k=='?')
print('total',tot,'outside app code (kernel/idle/other) %.1f%%'%(100*idle/tot))
app=tot-idle
for f,n in byfn.most_common(int(sys.argv[3]) if len(sys.argv)>3 else 45):
    if f.startswith('(outside') or f=='?': continue
    top=', '.join('%s %.0f%%'%(c[:50],100*m/n) for c,m in bycaller[f].most_common(2))
    print('%5.2f%%  %-90s | %s'%(100*n/app, f[:90], top))
