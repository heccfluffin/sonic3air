# "Who's the spy?", the song of Eggspionage's meetings. D dorian, slow and sneaky. Own notes, played by gen.cpp
# g++ -O3 -o gen synth.cpp; python3 song.py; ffmpeg -f f32le -ar 53267 -ac 2 -i song_n.f32 -ar 44100 -b:a 112k ../meeting.ogg
import subprocess, sys, random
BPM=100.0; Q=60/BPM/4; SWING=0.12       # a 16th, and how much later every second one comes
random.seed(7)
N={n:i for i,n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}
def p(s): return N[s[:-1]]+12*(int(s[-1])+1)
BARS=36; LOOP=BARS*16*Q
ev=[]
def at(bar,pos): return (bar*16+pos+(SWING if pos==int(pos) and int(pos)%2 else 0))*Q
def emit(kind,t,rest): ev.append((t,kind,rest))
def fm(inst,bar,pos,ln,note,vol,pan=0,slide=0): emit('fm',at(bar,pos),lambda t,i=inst:f'fm {i} {t:.5f} {max(ln*Q-.012,.03):.5f} {note} {vol} {pan} {slide}')
def psg(bar,pos,ln,note,vol,dec=26,att=0): emit('psg',at(bar,pos),lambda t:f'psg {t:.5f} {ln*Q-.01:.5f} {note} {vol} {dec} {att}')
def noise(bar,pos,vol,dec,rate=220000/4): emit('noise',at(bar,pos),lambda t:f'noise {t:.5f} {vol} {dec} {rate}')
def dac(name,bar,pos,vol): emit('dac',at(bar,pos),lambda t:f'dac {name} {t:.5f} {vol}')

# --- Harmony: name -> (bass root, three voices for the chords, notes for the ostinato)
CH={'Dm7':('D2',('F4','C5','E4'),('A5','E5','D5','C6','A5','F5')),
    'G9':('G1',('F4','B4','A4'),('B5','F5','D5','A5','B5','G5')),
    'Bb':('Bb1',('D4','A4','F4'),('A5','F5','D5','Bb5','A5','F5')),
    'Eh':('E2',('G4','D5','Bb4'),('Bb5','G5','E5','D6','Bb5','G5')),
    'A7':('A1',('G4','C#5','F4'),('C#6','G5','E5','A5','F5','E5')),
    'Gm9':('G1',('F4','A4','Bb3'),('A5','F5','D5','Bb5','A5','G5')),
    'C9':('C2',('E4','Bb4','D5'),('Bb5','E5','D5','G5','Bb5','C6')),
    'F':('F1',('E4','A4','C5'),('C6','A5','E5','G5','C6','A5')),
    # Dm with the bass creeping down: D, C#, C, B
    'D0':('D2',('F4','A4','D5'),('A5','F5','D5','A5','F5','D5')),
    'D1':('C#2',('F4','A4','C#5'),('A5','F5','C#5','A5','F5','C#5')),
    'D2':('C2',('F4','A4','C5'),('A5','F5','C5','A5','F5','C5')),
    'D3':('B1',('F4','A4','B4'),('A5','F5','B4','A5','F5','B4'))}
PROG='Dm7 Dm7 G9 G9 Dm7 Bb Eh A7  Gm9 C9 F Bb Eh A7 Dm7 Dm7  D0 D1 D2 D3 D0 D0 Bb A7  Dm7 Dm7 G9 G9 Dm7 Bb Eh A7  Dm7 G9 Dm7 A7'.split()
assert len(PROG)==BARS

# --- The melody: position in 16ths, note, length. A new instrument for each phrase of four bars
T={ 0:'2D5,1 4A5,1 5G#5,1 6G5,1 8F5,2 11D5,1 12F5,3', 1:'0D5,5', 2:'2D5,1 4B5,1 5Bb5,1 6A5,1 8G5,2 11F5,1 12D5,3', 3:'0F5,2 2E5,2 4D5,5',
    4:'2A4,1 3C5,1 4D5,3 8C5,1 9D5,1 10F5,2 12A5,3', 5:'0G5,2 3F5,1 4D5,4 10C5,1 11D5,1 12F5,3', 6:'0E5,3 4G5,3 8Bb5,3 12G5,2 14E5,2', 7:'0C#5,3 4F5,3 8E5,4',
    8:'0Bb4,2 2D5,2 4A5,4 10G5,2 12F5,2 14D5,2', 9:'0E5,6 8Bb4,2 10C5,2 12E5,3', 10:'0C5,2 2E5,2 4G5,4 10F5,2 12E5,2 14C5,2', 11:'0D5,6 8A4,2 10Bb4,2 12D5,3',
    12:'0G4,2 2Bb4,2 4D5,2 6E5,2 8G5,6', 13:'0F5,2 2E5,1 3Eb5,1 4E5,4 10C#5,2 12A4,3', 14:'0D5,6 8A4,1 9C5,1 10D5,2 12F5,3', 15:'0D5,7',
    16:'0A4,1 2A4,1 4A4,1 5G#4,1 6A4,3', 17:'0A4,1 2A4,1 4A4,1 5Bb4,1 6A4,3', 18:'0C5,1 2C5,1 4C5,1 5B4,1 6C5,3 10D5,1 11C5,1 12A4,3', 19:'0G#4,3 4B4,3 8D5,3 12F5,3',
    # Something's going on under the table: the hook in triplets, on another beat
    20:'0D5,1 2A5,1 3G#5,1 4A5,2 7F5,1 8D5,2 11E5,1 12F5,2', 21:'0F5,1.2 1.333E5,1.2 2.667C#5,1.2 4D5,3 8F5,1.2 9.333G5,1.2 10.667G#5,1.2 12A5,1.2 13.333G#5,1.2 14.667A5,1.2',
    22:'0D5,1 2Bb5,1 3A5,1 4Bb5,2 7G5,1 8E5,2 11F5,1 12G5,2', 23:'0E5,1.2 1.333F5,1.2 2.667G5,1.2 4C#6,3 8Bb5,1.2 9.333A5,1.2 10.667G5,1.2 12E5,1.2',
    24:'2D5,1 4A5,1 5G#5,1 6G5,1 8F5,2 11D5,1 12F5,3', 25:'0D5,3 6D5,1 7F5,1 8G5,1 9G#5,1 10A5,2 12D5,3', 26:'2D5,1 4B5,1 5Bb5,1 6A5,1 8G5,2 11F5,1 12A5,3', 27:'0G5,2 2F5,2 4D5,5',
    28:'2A4,1 3C5,1 4D5,3 8C5,1 9D5,1 10F5,2 12A5,3', 29:'0Bb5,2 3A5,1 4F5,4 10G5,1 11F5,1 12D5,3', 30:'0E5,3 4G5,3 8Bb5,3 12D6,3', 31:'0C#6,4 6Bb5,1 7A5,1 8G5,2 10E5,2 12C#5,2' }
LEAD=['vibes','flute','brass','guitar','reed','vibes','flute','organ']
LV={'vibes':.62,'flute':.54,'brass':.50,'guitar':.52,'reed':.50,'organ':.50}
import re
def notes(s): return [(float(a),p(b),float(c)) for a,b,c in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)',s)]
for b,s in T.items():
    ins=LEAD[b//4]
    for k,(a,n,l) in enumerate(notes(s)):
        sl=-1 if (ins in('guitar','brass','reed') and l>=3) else 0
        fm(ins,b,a,l,n,LV[ins],0,sl)
        # The third channel: an echo from the sides, and in the last part a second voice
        if b<24: fm(ins,b,a+3,l,n,round(LV[ins]*.26,3),-1 if k&1 else 1,0)
        else:
            sc=[2,4,5,7,9,11 if PROG[b] in('Dm7','G9') else 10,0]; m=n
            for _ in range(2):
                m-=1
                while m%12 not in sc: m-=1
            fm('flute' if ins=='vibes' else ins,b,a,l,m,round(LV[ins]*.45,3),1,0)

# --- Riffs in the gaps between the phrases (a different sound each time)
def riff(ins,b,s,vol,pan=0):
    for a,n,l in notes(s): fm(ins,b,a,l,n,vol,pan)
riff('guitar',1,'10G4,1 11G#4,1 12A4,1 14C5,1 15A4,1',.34,-1)
riff('vibes',3,'10D5,1 11F5,1 12B5,1 13A5,1 14F5,1 15D5,1',.40,1)
riff('brass',7,'12A4,1 14A4,1 15A4,1',.42,-1); riff('brass',7,'12C#5,1 14C#5,1 15C#5,1',.36,1)
riff('vibes',9,'14G5,1 15Bb5,1',.36,1)
riff('guitar',11,'14F5,1 15D5,1',.34,-1)
riff('guitar',15,'8D5,1 9F5,1 10G5,1 11G#5,1 12A5,1 13G5,1 14F5,1 15D5,1',.46,0)
for b in(16,17): riff('vibes',b,'10D6,1 12C#6,1 14A5,1' if b==16 else '10F6,1 12E6,1 14C#6,1',.42,1)
riff('epiano',19,'14B5,1 15D6,1',.4,1)
riff('guitar',27,'10D5,1 11E5,1 12F5,1 13F#5,1 14G5,2',.36,-1)
riff('reed',31,'14A4,1 15B4,1',.4,-1)
# The last four bars leave some room to think: only questions, and no answer
riff('reed',32,'4A4,1 5G#4,1 6A4,4',.56); riff('vibes',32,'12F5,1 13E5,1 14A5,2',.44,1)
riff('flute',33,'4B4,1 5A#4,1 6B4,4'.replace('A#','Bb'),.5); riff('vibes',33,'12G5,1 13F5,1 14B5,2',.44,-1)
riff('brass',34,'4D5,1 5C#5,1 6D5,4',.44); riff('guitar',34,'10A4,1 11C5,1 12D5,1 13F5,1 14E5,2',.36,1)
riff('strings',35,'0C#5,4 4E5,4 8G5,4 12Bb5,4',.5)

# --- Bass, creeping
for b,c in enumerate(PROG):
    r=p(CH[c][0]); r+=12 if r<p('F1') else 0
    if 20<=b<24:
        pat=[(0,0,5),(6,0,1),(7,12,1),(10,0,3),(14,3,1),(15,2,1)] if b%2==0 else [(0,0,4),(6,0,1),(8,0,3),(12,-2 if b==21 else 7,2),(14.667,1 if b==21 else 4,1)]
        for a,d,l in pat: fm('sub',b,a,l,r+d-(12 if r>p('G1') else 0),.68,0,3 if d>0 else 0)
        continue
    if 16<=b<24 and c.startswith('D'): pat=[(0,0,2),(3,0,1),(6,0,1),(8,12,1),(10,0,2),(14,0,1)]
    elif c in('A7',): pat=[(0,0,3),(6,7,1),(8,12,2),(10,10,1),(12,7,1),(14,4,1),(15,5,1)]
    elif b%4==3: pat=[(0,0,3),(6,3,1),(8,5,1),(9,6,1),(10,7,2),(13,10,1),(14,12,1),(15,11,1)]
    elif c in('F','Bb','C9'): pat=[(0,0,3),(6,0,1),(8,7,2),(11,9,1),(12,12,2),(14,7,1)]
    else: pat=[(0,0,3),(6,3,1),(8,5,2),(11,6,1),(12,7,2),(14,10 if b%2 else 5,1)]
    for a,d,l in pat: fm('bass',b,a,l,r+d,.80 if a==0 else .68)

# --- Chords on two FM channels, and the third note is a square wave
for b,c in enumerate(PROG):
    v=[p(x) for x in CH[c][1]]
    if 20<=b<24:          # Only stabs there
        for a in((0,1.5),(3,1),(10,1)): fm('epiano',b,a[0],a[1],v[0],.34,-1); fm('epiano',b,a[0],a[1],v[1],.34,1)
        continue
    soft=16<=b<24 or b>=32
    ins='strings' if soft or 8<=b<12 else 'epiano'
    hits=[(0,15)] if ins=='strings' else [(0,5),(7,2),(10,4)] if b%2==0 else [(0,5),(10,2),(13,2)]
    for a,l in hits:
        fm(ins,b,a,l,v[0],.40 if ins=='epiano' else .34,-1); fm(ins,b,a,l,v[1],.40 if ins=='epiano' else .34,1)
        psg(b,a,l,v[2],.20 if ins=='strings' else .30,2 if ins=='strings' else 16,.12 if ins=='strings' else 0)

# --- The little pattern that never stops, and its echo
for b,c in enumerate(PROG):
    o=[p(x) for x in CH[c][2]]
    for k,a in enumerate((0,3,6,8,11,14)):
        psg(b,a,1.6,o[k],.46 if b<32 else .36,52)
        psg(b,a+3,1.6,o[k],.17,52)

# --- Drums, and the clock
for b in range(BARS):
    sneaky=b<8 or b>=32; snaps=16<=b<24
    fill=b in(7,15,23,31)
    if 20<=b<24:
        # Half as fast, and the hats twice as fast
        dac('boom',b,0,.85); dac('boom',b,6,.7); dac('clap',b,8,.9); dac('boom',b,10 if b%2==0 else 11,.8)
        if b==22: dac('clap',b,15,.45)
        for a in range(0,16,2): noise(b,a,.42 if a%4==0 else .3,240)
        roll={20:(12,6),21:(6,3),22:(4,4),23:(4,3)}[b]
        for k in range(roll[1]): noise(b,roll[0]+k*(2/3),.24+.05*k,300)
        if b!=23: continue
    if snaps and b!=23:
        dac('kick',b,0,.75); dac('snap',b,4,.85); dac('snap',b,12,.85)
        if b%2: dac('kick',b,10,.6)
    elif b!=23:
        s='rim' if sneaky else 'snare'; v=.75 if sneaky else .72
        dac('kick',b,0,.85); dac(s,b,4,v); dac('kick',b,7,.55); dac('kick',b,10,.8)
        if not fill: dac(s,b,12,v)
        if not fill and b%2: dac('block',b,14,.42); dac('block',b,15,.32)
    if b==23: fill=True
    if fill:
        if b==15: seq=[(11,'tom1'),(12,'snare'),(13,'tom1'),(14,'tom2'),(15,'tom3')]
        elif b==23: seq=[(12,'tom1'),(13.333,'tom2'),(14.667,'tom3')]
        else: seq=[(12,'snare'),(13,'snare'),(14,'tom2'),(15,'tom3')]
        for a,n in seq: dac(n,b,a,.72)
    if b in(8,24): dac('crash',b,1,.5)
    for a in range(0,16,2):
        tick=(a%4==0)
        if b==23: continue
        if sneaky or snaps: 
            if tick: noise(b,a,.55 if a%8==0 else .36,300)
            elif not snaps: noise(b,a,.20,300)
        else:
            noise(b,a,.42 if not tick else .30,130 if a%8==6 else 260)
            if a in(6,14): noise(b,a+1,.16,300)

# Twice, as the end rings into the beginning
lines=[]
for rep in(0,1):
    for t,k,f in ev: lines.append((t+rep*LOOP,f(t+rep*LOOP)))
lines.sort()
out='\n'.join(l for _,l in lines)
subprocess.run(['./gen','song.f32',f'{LOOP:.6f}'],input=out.encode(),check=True)
import numpy as np
x=np.fromfile('song.f32',dtype=np.float32).reshape(-1,2)
pk=np.abs(x).max(); g=.80/np.percentile(np.abs(x),99.95); y=np.tanh(x*g*1.0)*.93
print('len',LOOP,'peak',pk,'gain',g,'rms',np.sqrt((y**2).mean()))
(y.astype(np.float32)).tofile('song_n.f32')
