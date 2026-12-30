# Wawario's album: twenty-one diss tracks for the meetings of Eggspionage, each with its own song. All of it is new, sadly.
# Writes the songs for the game's own sound driver, all in one file, and the lyrics with the time of each syllable, so that they can't get out of step:
#   python3 wawaraps.py wawaraps.bin ../../../../oxygenengine/source/oxygen/platform/3ds/N3DSWawaRaps.inc
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import re, sys
import songkit
from songkit import N, notes, chord, Song, SHARED, CARNIVAL, UP, SINGS

KNUCKLES = 0x0ef7c6
BANK = {'BASS': (SHARED, 0x15), 'POP': (SHARED, 0x14), 'STAB': (SHARED, 0x06), 'LEAD': (SHARED, 0x03), 'BRASS': (SHARED, 0x0a), 'FLUTE': (SHARED, 0x0f), 'PLUCK': (SHARED, 0x12), 'ORGAN': (SHARED, 0x18),
        'STRINGS': (SHARED, 0x19), 'BELLS': (SHARED, 0x10), 'CITY': (SHARED, 0x1c), 'LIGHTS': (SHARED, 0x21), 'FAIR': (CARNIVAL, 0), 'SLAP': (CARNIVAL, 1), 'PIPE': (CARNIVAL, 3), 'WHISTLE': (CARNIVAL, 4),
        'THUD': (KNUCKLES, 4), 'RIFF': (KNUCKLES, 5), 'BITE': (KNUCKLES, 6)}
LONG = ('BITE', 'LEAD', 'BRASS', 'FLUTE', 'STRINGS', 'CITY', 'FAIR', 'PIPE', 'WHISTLE')
HIGH = ('CITY', 'PIPE', 'WHISTLE', 'BELLS')       # Those sound an octave higher than they're written
DRUMS = {'K': 0x97, 'k': 0x86, 'S': 0x93, 's': 0x81, 'B': 0x9f, 'M': 0xc3, 'L': 0xc0, 'W': 0xa9, 'G': 0xaa, 'C': 0xa5, 'H': 0xb6, 'Z': 0xb2, 'D': 0xbd, 'O': 0x9d, 'X': 0x88,
         '1': 0x82, '2': 0x83, '3': 0x84, '4': 0x85, 'l': 0x8a, 'i': 0x8b, 'j': 0x8c}

# ----- The album
# Lyrics: syllables in capitals are the ones that hit the beat, a slash is where a word is cut into syllables, and % is the victim.
# q: frames of a step, sixteen (or twelve) in a bar. Everything's a bar long: an intro, four lines, a break, four lines, and the end
TRACKS = []
def track(title, **k): TRACKS.append(dict(title=title, **k))

track('YOU STINK (OFFICIAL)', shout='YO! YO! YO! YOOO!', q=8, swing=2, prog='Gm Gm Eb Cm D7 Gm Gm Eb Cm D7 Gm', lead='BITE',
    drums=['K..ZS..KK.K.S..Z', 'K..ZS..KK.K.S.SS'], hats='2.1.2.1.2.1.2.11', bass=['0..00.7.0..05.7.', '0..00.7.0.3.4.5.'], comp=('STAB', '..x...x...x..x..', 0x0b), squares='0.2.1.3.0.2.1.3.',
    intro='0G4,1.6 2G4,1.6 4Bb4,1.6 6G4,1.6 8D4,1.6 10F4,1.6 12G4,3', middle='0D5,1 2Db5,1 4C5,1 6Bb4,1 8G4,3 12D4,1.5 14F4,1.5', end='0G4,1.6 2G4,1.6 4Bb4,1.6 6Db5,1 7C5,1 8G4,5',
    lines=['yo % your SOCKS have a SMELL so STRONG', 'the BAD/niks QUIT! and they SANG this SONG!', 'you WASHED your HAIR in a BOWL of STEW', 'the STEW got UP and it RAN from YOU!',
           'my NOSE filed TAX/es and MOVED to SPACE', 'it LEFT me a NOTE that says "FIX that FACE!"', "I'm WA/wa/RI/o! I SMELL like a KING", 'of GAR/lic and CHEESE and... an/OTH/er THING!'])

track('NINE BILLION RINGS', shout='CHA-/CHING! CHA-/CHING! WAWA/RI/OOO!', q=9, prog='Cm|Ab Cm Ab Cm G7 Cm|G7 Cm Ab Fm G7 Cm', lead='BELLS',
    drums=['O.....O.S.....O.', 'O..O..O.S....OO.'], hats=['2.2.2.2.2.2.2222', '2.2.2222.2.2.222'], bass=['0---------0---5-', '0------8--0-----'], comp=('STRINGS', 'x---------------', 0x0d), squares='................',
    intro='0G5,1.5 2Eb5,1.5 4C5,1.5 6G5,1.5 8Ab5,1.5 10G5,1.5 12Eb5,3', middle='0C6,1.5 2G5,1.5 4Eb5,1.5 6C6,1.5 8B5,1.5 10G5,1.5 12D5,3', end='0G5,1.5 2Eb5,1.5 4C5,1.5 6B4,1.5 8C5,6',
    lines=['I got NINE BIL/lion RINGS in my UN/der/PANTS', "and % got ONE and it's FULL of ANTS", 'I BOUGHT the MOON and I ATE the TIP', "YOU bought a BOAT and it's JUST the DRIP",
           'my CHAIN is so HEAV/y I FELL down/STAIRS', 'my WAL/let has WAL/lets that COME in PAIRS', 'so COUNT my MON/ey! one... TWO... uhh... TEN!', 'I LOST my PLACE so I START a/GAIN!'])

track("FEET (DON'T LOOK DOWN)", shout='ONE! TWO! UHH... FEET!', q=8, swing=1, prog='E7 E7 E7 A7 E7 E7 A7 A7 E7 B7 E7', lead='CITY',
    drums=['K..SS..KK..KS..s', 'K..SS..KK.KKS.sS'], hats='2121212121212121', bass=['0..80.7.0.340.7.', '0..80.7.8.7.5.3.'], comp=('POP', '..x..x....x..x.x', 0x0a), squares='................',
    intro='0E5,.8 1.5G5,.8 3E5,.8 4D5,.8 6E5,1.6 9B4,.8 10D5,.8 12E5,2.5', middle='0G5,.8 1G#5,.8 2B5,1.6 5G5,.8 6E5,1.6 8D5,.8 10B4,.8 11D5,.8 12E5,2.5', end='0E5,.8 1.5G5,.8 3E5,.8 4D5,.8 6B4,.8 8E4,5',
    lines=['now LA/dies and GERMS, look at MIS/ter %', 'no, NOT at the FACE! at the FEET! what a SIGHT!', "with TOES like po/TA/toes, just BOIL 'em a LOT", "I COUNT/ed e/LEV/en! is THAT all you've GOT?!",
           'you STEPPED on the BEACH and you MADE a new LAKE', 'you TAP/dance just ONCE and the CON/ti/nents BREAK', "don't TAKE off your SHOES or the FLOW/ers will DIE", 'not E/ven my BUTT smells like THAT! and I TRY!'])

track('GARLIC GANGSTA', shout='YEAH... MM-/HM... SMELL THAT?', q=10, swing=1, prog='Am Am Am G F Am Am F G E7 Am', lead='WHISTLE',
    drums=['O...S..O..O.S...', 'O...S..O.OO.S..Z'], hats='2.112.112.112.11', bass=['0---..0-3-0-7-0-', '0---..0-8-7-5-n-'], comp=('ORGAN', 'x-----..x---..x-', 0x0e), squares='................',
    intro='0E6,5 6D6,1.8 8C6,3.5 12A5,3.5', middle='0A6,3 4G6,1.8 6E6,5 12D6,1.8 14C6,1.8', end='0E6,3 4D6,1.8 6C6,1.8 8A5,7',
    lines=['I ROLL down the STREET in a SHOP/ping CART', 'with GAR/lic for POCK/ets and CHEESE for a HEART', "if % wants SMOKE, then here's ON/ion SMOKE", "now EV/ry/one's CRY/ing! I ATE the whole JOKE!",
           'I BREATHE on the FLOW/ers, they SA/lute me: "SIR!"', "I BREATHE on your CAT and she LOST all her FUR", "my BREATH has a LI/cense, my BREATH has a JOB", 'and YOU smell like SOAP! what a WEIR/do! what a SLOB!'])

track('OOMPAH BUTT POLKA', shout='HEY! HEY! LIFT YOUR BUTT!', q=7, prog='F|C7 F F C7 C7 F F Bb F C7 F', lead='FAIR',
    drums=['K..kS..kK..kS..k', 'K..kS..kK.K.S.SS'], hats='....2.......2...', bass=['0...5...0...5...', '0...5...0.2.3.n.'], comp=('BRASS', '....x.......x...', 0x0a), squares='..0.1.2...0.1.2.',
    intro='0C5,1.6 2F5,1.6 4A5,1.6 6F5,1.6 8G5,1.6 10A5,1.6 12Bb5,1.6 14G5,1.6', middle='0A5,1.6 2A5,.8 3Bb5,.8 4C6,1.6 6A5,1.6 8G5,1.6 10E5,1.6 12F5,3', end='0A5,1.6 2F5,1.6 4G5,1.6 6E5,1.6 8F5,2 12F5,2',
    lines=['it\'s OOM-pah and OOM-pah and % has no BUTT!', 'you SAT on a CHAIR and the CHAIR shouted "WHAT?!"', 'now MY butt has MUS/cles, it LIFTS up a CAR', "and YOUR butt went MISS/ing! it can't have got FAR!",
           'I DANCE on the TA/ble, the TA/ble goes FLAT', "I DANCE on your PIZ/za! you're WEL/come for THAT!", "it's OOM-pah and OOM-pah! come CLAP for my GUT!", "it's GOT its own BIRTH/day! and YOU'VE got no BUTT!"])

track("BEEP BOOP, YOU'RE A FOOL", shout='BEEP! BOOP! LOAD/ING IN/SULTS!', q=7, prog='Dm Dm Dm Bb C Dm Dm Bb C A7 Dm', lead='LIGHTS',
    drums=['O..OS..O..O.S...', 'O..OS..O.OO.S.S.'], hats='2.2.2.2.2.2.2.21', bass=['0.0.8.0.0.8.0.8.', '0.0.8.0.7.7.8.n.'], comp=('PLUCK', '0.1.2.3.2.1.0.2.', 0x0b), squares='3..2..1..3..2.1.',
    intro='0D5,.7 1D5,.7 3D6,.7 4D5,.7 6A5,.7 8D5,.7 9D5,.7 11F5,.7 12E5,.7 14C5,.7', middle='0D6,.7 1C6,.7 2A5,.7 3F5,.7 4D5,.7 6D6,.7 8D5,.7 9F5,.7 10A5,.7 11C6,.7 12D6,2', end='0D5,.7 1D5,.7 3D6,.7 4A5,.7 6F5,.7 8D5,4',
    lines=["now I am a RO/bot! beep BOOP! beep BURP!", 'I SCANNED % and I DIS/cov/ered a TWERP!', 'your BRAIN is a DISK and the DISK is all BLANK', 'and SOME/bod/y FILLED it with GRA/vy! no THANK/s!',
           'ER/ror! ER/ror! a FACE wasn\'t FOUND!', 'I SEARCHED in your POCK/ets, I SEARCHED on the GROUND', "your BAT/ter/y's LOW and your AN/ten/na's DUMB", 'please IN/sert a COIN! or a SAND/wich! or GUM!'])

track('LASAGNA VENDETTA', shout='MAM/MA MI/A! WHO TOUCHED IT?!', q=9, beat=3, prog='Em Em Am B7 Em Em|B7 Am Em B7 B7 Em', lead='PLUCK',
    drums=['K..S.SK..S.S', 'K..S.SK.KSSS'], hats='2.12.12.12.1', bass=['0..5..0..5..', '0..5..0.2.n.'], comp=('STAB', '..x..x..x..x', 0x0c), squares='012012012012',
    intro='0E5,.9 1F#5,.9 2G5,.9 3A5,.9 4G5,.9 5F#5,.9 6G5,.9 7F#5,.9 8E5,.9 9B4,2.5', middle='0B5,.9 1A5,.9 2G5,.9 3A5,.9 4G5,.9 5F#5,.9 6G5,.9 7F#5,.9 8E5,.9 9D#5,2.5', end='0E5,.9 1F#5,.9 2G5,.9 3F#5,.9 4E5,.9 5D#5,.9 6E5,2 9E4,2',
    lines=['you TOUCHED my la/SA/gna! you TOUCHED it with HANDS!', 'now % must FIGHT me in SEV/en/teen LANDS!', 'I SLAP you with NOO/dles, I HIT you with CHEESE', 'I THROW a big MEAT/ball right IN/to your KNEES',
           "my GRAND/ma is CRY/ing, my GRAND/pa's a HAM", "you DON'T know the PAIN of the SAUCE that I AM!", "so SAY that you're SOR/ry, and SAY it in SOUP!", 'or SLEEP with the FISH/es! they SLEEP in a GROUP!'])

track('SECRET AGENT NOODLEHEAD', shout='PSST! HEY! OV/ER HERE!', q=7, prog='Em|B7 Em Em C B7 Em Em C Am B7 Em', lead='CITY',
    drums=['K..KS...K.K.S..K', 'K..KS...K.K.S.SS'], hats='2.2.2.2.2.2.2.2.', bass=['0.0.0.0.3.3.4.4.', '0.0.0.0.5.4.3.n.'], comp=('POP', '....x..x....x...', 0x0c), squares='................',
    intro='0E4,.8 2G4,.8 4Bb4,.8 6A4,1.6 9E4,.8 10G4,.8 12F#4,3', middle='0B4,.8 2D5,.8 4F5,.8 6E5,1.6 9B4,.8 10Bb4,.8 12A4,.8 14G4,1.6', end='0E4,.8 2G4,.8 4Bb4,.8 6B4,.8 8D#5,6',
    lines=["yes, % is a SPY and I'LL tell you WHY", "you WINKED with the WRONG one! that ISN'T an EYE!", 'you HID in a BUSH with a HAT like a LAMP', 'the BUSH called the COPS and the LAMP/shade got DAMP',
           'your SU/per dis/GUISE was a MUS/tache of BREAD', 'a PI/geon came BY and it NIB/bled your HEAD', 'your SE/cret code/NAME is your NAME, on/ly SLOW', "you're DOU/ble-oh-NOTH/ing! and NOW we all KNOW!"])

track('WAWA WAWA (WAWA)', shout='WA! WA! WA! WAAA!', q=7, prog='Fm Fm Fm Db Eb Fm Fm Db Eb C7 Fm', lead='BITE',
    drums=['O...O...O...O...', 'O...O...O...O.ZZ'], hats='..2...2...2...2.', bass=['..0...0...0...0.', '..0...0...8...n.'], comp=('ORGAN', '..x...x...x...x.', 0x0c), squares='0123210301232103',
    intro='0F4,.8 1F4,.8 3F4,.8 4F4,.8 6Ab4,1.6 8F4,.8 9F4,.8 11F4,.8 12Eb4,1.6 14C4,1.6', middle='0F4,.8 1F4,.8 3F4,.8 4Ab4,.8 6Bb4,1.6 8C5,.8 9C5,.8 11Bb4,.8 12Ab4,1.6 14G4,1.6', end='0F4,.8 1F4,.8 3F4,.8 4F4,.8 6Ab4,1.6 8F4,5',
    lines=['WA/wa WA/wa WA/wa WAAA!', 'WA/wa % WA/wa! HAAA!', 'wa/WA! wa/WA! and WA/wa wa/WEE!', "I for/GOT all the WORDS but I'M still ME!",
           "it's WA/wa and WA/wa and PLAY it on LOOP", 'and WA/wa means YOU, and it RHYMES with POOP', 'WA/wa WA/wa... I DROP the BASS!', 'I DROPPED it! it LAND/ed right ON your FACE!'])

track('LOVE SONG (NOT FOR YOU)', shout='OOOH... BA/BY... AHEM!', q=10, prog='FM7 FM7 Em7 Dm7 C FM7 FM7 Em7 Dm7 G7 C', lead='FLUTE',
    drums=['K.....K.S...K...', 'K.....K.S...K.s.'], hats='1.1.1.1.1.1.1.1.', bass=['0-----0-5---0-3-', '0-----0-8---7-n-'], comp=('STRINGS', 'x---------------', 0x0c), squares='0...2...3...1...',
    intro='0A5,3.8 4C6,1.8 6E6,5.5 12D6,1.8 14C6,1.8', middle='0E6,3.8 4C6,1.8 6A5,3.8 10G5,1.8 12A5,3.8', end='0G5,3.8 4E5,3.8 8C5,7',
    lines=['oh BA/by, your EYES... are too CLOSE to your NOSE', 'your NOSE is too CLOSE to an OLD gar/den HOSE', 'oh % your VOICE is like AN/gels... who FELL', 'down SEV/en/ty STAIRS and right IN/to a WELL',
           "I'd CLIMB ev/ery MOUN/tain and SWIM ev/ery SEA", "to BE some/place ELSE! that's the PLACE I would BE!", 'so GIVE me your HAND... not THAT one... oh, EW!', "this SONG'S for my SAND/wich! it WAS/n't for YOU!"])

track('LORD OF THE TOILET', shout='DOOT DOOT DOOT! FLUSH!', q=8, prog='G G D7 G D7 G|D7 Em Am D7 D7 G', lead='PLUCK',
    drums=['k.......k.......', 'k.......k...s.ss'], hats='................', bass=['0...3...5...3...', '0...3...5.4.3.n.'], comp=('PLUCK', '0.1.2.3.2.1.0.1.', 0x0d), squares='................',
    intro='0D5,.8 1E5,.8 2D5,.8 3C5,.8 4B4,1.6 6G4,1.6 8B4,.8 9C5,.8 10D5,.8 11E5,.8 12D5,3', middle='0G5,1.6 2F#5,.8 3E5,.8 4D5,1.6 6B4,1.6 8C5,.8 9D5,.8 10C5,.8 11B4,.8 12A4,3', end='0B4,.8 1C5,.8 2D5,1.6 4G5,1.6 6F#5,1.6 8G5,2.5 12G4,2.5',
    lines=['now HEAR ye! and HEAR ye! I\'m FAN/cy to/DAY!', 'I POW/dered my BUTT in the ROY/al/est WAY', 'Sir % of STINK/ing/ton, KNEEL on the FLOOR!', 'I KNIGHT you with PLUNG/ers! now KNEEL a bit MORE!',
           "your CAS/tle's a BUCK/et, your HORSE is a MOP", 'your CROWN is a WAF/fle with SYR/up on TOP', 'the KING needs a MO/ment, so TURN a/way, PLEASE', "I'm SIT/ting my THRONE... it's a THRONE made of CHEESE"])

track('WHERE ARE YOUR KNEES?', shout='KNEES UP! WAIT... WHERE?!', q=7, prog='Bb Bb Gm Eb F7 Bb|F7 Bb Gm Eb F7 Bb', lead='BRASS',
    drums=['K...S...K...S...', 'K...S...K.K.S.SS'], hats='..2...2...2...2.', bass=['0...3...5...6...', '0...3...5.6.5.n.'], comp=('STAB', '..x...x...x...x.', 0x09), squares='................',
    intro='0F4,.8 1G4,.8 2Bb4,1.6 5Bb4,.8 6D5,1.6 8C5,.8 9Bb4,.8 10G4,1.6 12F4,1.6 14Bb4,1.6', middle='0D5,1.6 2F5,.8 3D5,.8 5C5,.8 6Bb4,1.6 8Eb5,1.6 10D5,.8 11C5,.8 12C5,1.6 14A4,1.6', end='0F4,.8 1G4,.8 2Bb4,1.6 5Bb4,.8 6D5,1.6 8Bb4,1.6 12Bb4,2',
    lines=["now PICK it up! PICK it up! % has no KNEES!", 'you TRAD/ed them BOTH for a PIECE of old CHEESE', 'you WALK like a LAD/der, you SIT like a PLANK', 'you WENT for a SWIM and you SANK and you SANK',
           "now I'VE got a DOZ/en! I KEEP them in JARS!", "there's KNEES on my EL/bows and KNEES on my CARS", 'so PICK it up! PICK it up! WHAT\'S that? oh, NO!', "you CAN'T pick it UP, 'cause you CAN'T bend that LOW!"])

track('MY HORSE IS SMARTER', shout='GID/DY UP! GID/DY DUMB!', q=6, prog='A A D A E7 A A D A E7 A', lead='WHISTLE',
    drums=['K.s.S.s.K.s.S.s.', 'K.s.S.s.K.s.SsSs'], hats='................', bass=['0...5...0...5...', '0...5...0.2.3.n.'], comp=('PLUCK', '0.2.1.3.0.2.1.3.', 0x0a), squares='..x...x...x...x.',
    intro='0A5,.8 1B5,.8 2C#6,.8 3E6,.8 4F#6,1.6 6E6,.8 7C#6,.8 8A5,.8 9B5,.8 10C#6,.8 11B5,.8 12A5,3', middle='0E6,.8 1E6,.8 2F#6,.8 3E6,.8 4C#6,1.6 6A5,1.6 8B5,.8 9C#6,.8 10B5,.8 11A5,.8 12F#5,1.6 14E5,1.6', end='0A5,.8 1B5,.8 2C#6,.8 3B5,.8 4A5,1.6 6E5,1.6 8A5,1.6 12A5,2',
    lines=['well, MY horse can READ and MY horse can WRITE', 'and % tried to SPELL and it TOOK you all NIGHT', 'my HORSE does my TAX/es, my HORSE drives the BUS', "my HORSE went to COL/lege! she's TOO good for US!",
           'you ASKED her a QUES/tion, she LAUGHED till she NEIGHED', 'she BEAT you at CHESS, and she HAD/n\'t e/ven PLAYED', 'yee-HAW and yee-HAW! she\'s a GEN/ius! a STAR!', "she's REAL/ly a CRATE! that's how STU/pid you ARE!"])

track('YOUR MOM CALLED', shout='RING... RING... HEL/LO?', q=9, beat=3, prog='C C F G7 C C Am F G7 G7 C', lead='BELLS',
    drums=['............', 'k..s..k..s..'], late=['M..B..M..B..', 'M..B..M.MBBB'], hats='............', bass=['0-----5-----', '0-----5--n--'], comp=('BELLS', '0..1..2..1..', 0x0d), squares='................',
    intro='0G5,2.8 3E5,2.8 6C5,2.8 9E5,2.8', middle='0C4,.9 1C4,.9 2C4,.9 3Eb4,.9 4Eb4,.9 5Eb4,.9 6F4,.9 7F#4,.9 8G4,3', end='0G5,2.8 3E5,2.8 6C5,5.5',
    lines=['now HUSH, lit/tle % and DON\'T say a WORD', "your MOM/my just CALLED! and you'll NEV/er guess what I HEARD!", 'she TRAD/ed you IN for the HALF of a HAM', 'the HAM does the DISH/es! the HAM calls her "MA\'AM"!',
           "your BED/room's a SAU/na for SAU/sag/es NOW", 'they WEAR all your SLIP/pers! don\'t ASK me quite HOW!', 'she SENDS you a KISS and a BILL for the CAB', 'good NIGHT and sleep TIGHT! with a JAB! and a JAB!'])

track('HIGH NOON, LOW IQ', shout='WAH-/WAH-/WAAAH...', q=9, prog='Dm Dm Bb C Dm Dm Dm Bb Gm A7 Dm', lead='WHISTLE',
    drums=['k..kk.k.k..kk.k.', 'k..kk.k.k..kk.ss'], hats='................', bass=['0-----5-0-----5-', '0-----5-8---7-n-'], comp=('PLUCK', 'x..xx.x.x..xx.x.', 0x0c), squares='................',
    intro='0A5,.8 1D6,.8 2A5,.8 3D6,.8 4A5,5 10F5,1.6 12G5,1.6 14D5,1.8', middle='0A5,.8 1D6,.8 2A5,.8 3D6,.8 4A5,3.5 8F6,1.8 10E6,1.8 12C6,1.8 14A5,1.8', end='0A5,.8 1D6,.8 2A5,.8 3D6,.8 4A5,3.5 8D6,7',
    lines=['this TOWN is too SMALL for the TWO of my CHINS', 'so DRAW, ug/ly %! and the FAT/test one WINS!', "I DREW you a PIC/ture! it's YOU on a PIG!", "the PIG is a/SHAMED, so it's WEAR/ing a WIG",
           'my HORSE is a BAR/rel, my SWORD is a PEAR', 'my HAT is a HOUSE, and a FAM/ly lives THERE', "the SUN'S go/ing DOWN and so IS your I. Q.", "it SAID it can't STAND be/ing UP there with YOU!"])

track('DOOM TUTU', shout='RAAA/AAA/AAAH!', q=7, prog='Em Em Em F E7 Em Em F Em F Em', lead='LEAD',
    drums=['KKKKBKKKKKKKBKKK', 'KKKKBKKKKKKKBBBB'], hats='2...2...2...2...', bass=['0.000.000.000.00', '0.000.000.11.33.'], comp=('BITE', 'x.xxx.xxx.xxx.xx', 0x0b), squares='................',
    intro='0E5,.7 1E5,.7 2Bb5,.7 3A5,.7 4E5,.7 5E5,.7 6G5,.7 7F5,.7 8E5,.7 9F5,.7 10E5,.7 11D#5,.7 12E5,3', middle='0B5,.7 1C6,.7 2B5,.7 3A5,.7 4B5,.7 5A5,.7 6G5,.7 7F5,.7 8G5,.7 9F5,.7 10E5,.7 11D#5,.7 12E5,3', end='0E5,.7 1E5,.7 2Bb5,.7 3A5,.7 4E5,1.6 6F5,1.6 8E5,6',
    lines=['RAAAH! your SOUL is a SOG/gy old TOWEL!', 'RAAAH! and % has the BRAINS of an OWL!', 'the DARK/ness was COM/ing! it WANT/ed to ROAM!', 'it SAW you and CRIED and it WENT right back HOME!',
           "your HEAD is on FIRE! oh, WAIT! that's your HAIR!", "the DE/mons be/LOW say you GIVE them a SCARE!", "it's DOOM! and it's DOOM! in a PINK lit/tle SKIRT!", "I'm PRET/ty! I'm HEAV/y! I'm BIG! and I HURT!"])

track('BIRTHDAY SAMBA (NOT YOURS)', shout='WHO WANTS CAKE?! TOO LATE!', q=7, prog='C C Am Dm G7 C C Am Dm G7 C', lead='FLUTE',
    drums=['K.3K4.K.K.3K4.3.', 'K.3K4.K.K.1234S.'], hats='2.112.112.112.11', bass=['0..00-5.0..00-5.', '0..00-5.8..75.n.'], comp=('ORGAN', 'x.x..x.x..x.x..x', 0x0c), squares='................',
    intro='0G5,.8 1A5,.8 2C6,1.6 5E6,1.6 8D6,.8 9C6,.8 10A5,1.6 13G5,1.6', middle='0E6,1.6 2D6,.8 3C6,1.6 5A5,1.6 8C6,.8 9D6,.8 10E6,1.6 12G6,3', end='0G5,.8 1A5,.8 2C6,1.6 5E6,1.6 8C6,1.6 12C6,2',
    lines=["a HAP/py birth/DAY to you, %! it's NOT to/DAY!", 'I ATE up your CAKE and I THREW you a/WAY!', "you're TURN/ing a HUN/dred! you LOOK like you're MORE!", 'your WRIN/kles have WRIN/kles! they\'re SCRAP/ing the FLOOR!',
           "I GOT you a PRES/ent! it's EMP/ty! sur/PRISE!", "it's JUST like your HEAD, but a MUCH nic/er SIZE!", "so SHAKE it! and SHAKE it! oh NO! now you're BROKE!", 'you BLEW out the CAN/dles! your BREATH made them CHOKE!'])

track('DISCO INFERIOR', shout='OW! LOOK AT ME! OW!', q=8, prog='Am Am Dm G C Am Dm G E7 E7 Am', lead='STRINGS',
    drums=['K...S...K...S...', 'K...S...K...S.HS'], hats='1.2.1.2.1.2.1.2.', bass=['0.8.0.8.0.8.0.8.', '0.8.0.8.0.8.5.n.'], comp=('POP', '..x..x..x.x..x..', 0x0b), squares='0.1.2.3.2.1.2.3.',
    intro='0A5,1.6 2C6,.8 3B5,.8 4A5,1.6 6E5,1.6 8A5,.8 9B5,.8 10C6,.8 11D6,.8 12E6,3.5', middle='0E6,1.6 2D6,.8 3C6,.8 4D6,1.6 6C6,.8 7A5,.8 8C6,.8 9A5,.8 10G5,.8 11E5,.8 12A5,3.5', end='0A5,1.6 2C6,.8 3B5,.8 4E5,1.6 6E5,1.6 8A5,6',
    lines=["now SPIN, lit/tle MON/key! there's GUM on your SHIRT!", 'when % hits the DANCE/floor, the DANCE/floor gets HURT!', 'you MOVE like a FRIDGE that got PUSHED down a HILL', 'the MIR/ror ball SAW you, and NOW it feels ILL!',
           'my PANTS are so SHIN/y, the SUN wears a SHADE', 'my HIPS are a LEG/end! my HIPS have been PAID!', "you've GOT two left FEET, and they're BOTH on the RIGHT!", 'go HOME, lit/tle DISH/rag! I OWN the whole NIGHT!'])

track('I ATE THE DRUMS', shout='PFFT! TSS! BURP! ...YUM!', q=8, swing=1, prog='C C C C C C C C C C C', lead='RIFF',
    drums=['O.Z.S.Z.O.OZS.Z.', 'O.Z.S.Z.4.3.2.1.'], late=['O.ZWS.ZHO.OZS.ZG', 'O.ZCS.Z.4.3.2.1.'], hats='................', bass=['0---............', '0---....0---....'], comp=('THUD', '................', 0x0c), squares='................',
    intro='0C3,1.6 2C3,1.6 4Eb3,1.6 8C3,1.6 10C3,1.6 12F#3,1.6 14F3,1.6', middle='0C4,1 1B3,1 2Bb3,1 3A3,1 4Ab3,1 5G3,1 6F#3,1 7F3,1 8C3,5', end='0C3,1.6 2C3,1.6 4Eb3,1.6 8C3,5',
    lines=['go BOOTS and go CATS and go BOOTS and go CATS', 'and % has PAR/ents, and BOTH of them are HATS', "it's PFFT and it's TSS and a BURP on the TWO", "I ATE ev/ery DRUM, so the DRUM is now YOU!",
           'I HIT you like THIS and you GO like a "BONK"', 'your HEAD is so HOL/low, it GIVES me a "HONK"', 'go BOOTS and go CATS and then ONE big old FART', "that WAS/n't a NOISE! that was MOD/ern/est ART!"])

# heccfluffin wanted one that opens like a sitcom of the nineties: a scratch, a bouncy beat, and right into the story
track('THE WAWA PRINCE OF SMELL-AIR', shout='WIK/KA WIK/KA! STO/RY TIME!', q=8, swing=2, prog='G|D7 G Em C D7 G|D7 G Em C D7 G', lead='WHISTLE',
    drums=['K..KS..K.KK.S.Z.', 'K..KS..K.KK.S.ZZ'], hats='2.2.2.2.2.2.2.21', bass=['0..0..5.0..8.5.3', '0..0..5.0.3.4.n.'], comp=('ORGAN', '..x...x..x....x.', 0x0a), squares='................',
    intro='0D6,.8 1.5B5,.8 3D6,.8 4E6,1.6 6D6,.8 7B5,.8 8A5,.8 9.5F#5,.8 11A5,.8 12D6,3', middle='0B5,.8 1D6,.8 2E6,1.6 4D6,.8 5B5,.8 6G5,1.6 8F#5,.8 9A5,.8 10C6,1.6 12A5,3', end='0D6,.8 1.5B5,.8 3D6,.8 4E6,1.6 6D6,1.6 8G5,5',
    lines=['now HERE is the TALE of how % fell DOWN', 'right IN/to the TOI/let on TOP of the TOWN', 'I TOOK you to COURT for the CRIME of your FACE', 'the JUDGE took one LOOK and he LEFT the whole PLACE',
           'a CAB drove me OFF with a FISH in the SEAT', "it SAID \"yo, you're WEIRD!\" and it SMELLED like your FEET", 'I CAME to my CAS/tle, I KICKED in the DOOR', 'and YOU were the DOOR/mat! get BACK on the FLOOR!'])

track('THE FINAL DISS (DELUXE EDITION)', shout='BE/HOLD! THE LAST ONE! PROB/AB/LY!', q=8, prog='Cm Cm Ab Fm G7 C#m|A C#m A F#m G#7 C#m', lead='BRASS',
    drums=['M...M.M.M...B...', 'M...M.M.M...B.BB'], late=['M..MB..MM.M.B..M', 'M..MB..MM.M.BBBB'], hats='................', bass=['0-------0---5---', '0-------0---n---'], comp=('STRINGS', 'x---------------', 0x0a), squares='0.1.2.3.2.1.2.3.',
    intro='0C5,2.8 3C5,.8 4G5,3.8 8F5,.8 9Eb5,.8 10D5,.8 11Eb5,.8 12C5,3.5', middle='0C#5,2.8 3C#5,.8 4G#5,3.8 8A5,1.6 10B5,1.6 12C#6,3.8', end='0C#5,2.8 3C#5,.8 4G#5,2.8 7B4,.8 8C#5,7',
    lines=['from THE ve/ry START there was ON/ly a BUTT', "it O/pened its MOUTH, and it WOULD/n't stay SHUT", 'that BUTT was called % and the WORLD start/ed CRY/ing', 'the MOUN/tains said "OUCH!" and the O/cean said "I\'M TRY/ing!"',
           'then I came from HEAV/en (the FRIDGE) in my CAP', 'I PUNCHED a whole CEN/tury! AND took a NAP!', "they'll SING of this DISS for a THOU/sand more YEARS", "they'll SING it with GAR/lic and CHEESE in their EARS!"])

assert len(TRACKS) == 21

# ----- When which syllable comes
def cut(line):
    # Into (text, is it stressed, is it the victim's name), with spaces and all
    out = []
    for word in line.split(' '):
        parts = word.split('/')
        for k, part in enumerate(parts):
            letters = re.sub(r'[^A-Za-z%]', '', part)
            loud = '%' in part or (letters.isupper() and letters not in ('I',))
            out.append([part.upper() + (' ' if k + 1 == len(parts) else ''), loud, '%' in part])
    out[-1][0] = out[-1][0].rstrip()
    return out
def place(parts, beat):
    bar = beat * 4
    # The best way through the bar: what's loud on the beat, the last one on the fourth, and everything else evenly in between. It may begin before the bar
    first = 1 - beat
    n = len(parts); at = {None: (0, [])}
    for k, (text, loud, name) in enumerate(parts):
        nxt = {}
        for slot in range(first, bar - 1):
            on = 0 if slot % beat == 0 else 1.5 if beat == 4 and slot % 2 == 0 else 4
            cost = on if loud else (2.6 if slot % beat == 0 else .3)
            if k == n - 1 or all(not q[1] for q in parts[k + 1:]) and loud: cost += abs(slot - beat * 3) * .8
            if slot < 0: cost += (.4 if not loud else 6)
            for last, (c, way) in at.items():
                if last is None: total = c + cost
                else:
                    gap = slot - last; need = 2 if parts[k - 1][2] else 1
                    if gap < need: continue
                    total = c + cost + (gap - bar * .85 / n) ** 2 * .12 + (.6 if gap == 1 and loud and parts[k - 1][1] else 0)
                if slot not in nxt or total < nxt[slot][0]: nxt[slot] = (total, way + [slot])
        at = nxt
    return min(at.values())[1]

# ----- And the songs
def build(t):
    beat = t.get('beat', 4); steps = beat * 4; q = t['q']; swing = t.get('swing', 0)
    prog = t['prog'].split(); assert len(prog) == 11 and not any('|' in prog[b] for b in (1, 2, 3, 4, 6, 7, 8, 9)), t['title']
    song = Song(q * steps // 8, 11); song.BAR = q * steps
    UP.clear(); SINGS.clear(); have = {}
    def ins(name):
        if name not in have:
            have[name] = song.voice(*BANK[name], sings=name in LONG)
            if name in HIGH: UP[have[name]] = -12
        return have[name]
    def when(b, s): whole = int(s // 1); return b * song.BAR + round(s * q) + (swing if whole % 2 else 0)
    def fm(ch, b, s, l, n, who, vol, pan=0):
        a, e = when(b, s), when(b, s + l); song.FM[ch].append((max(a, 0), max(e - a, 2), n + UP.get(ins(who), 0), ins(who), vol + 4, pan, 0))
    def psg(ch, b, s, l, n, env, vol): a, e = when(b, s), when(b, s + l); song.PSG[ch].append((a, max(e - a, 2), n, env, vol, 0, 0))
    def of(x, b): return x if isinstance(x, str) else x[1 if b in (4, 9) else 0]
    lines = []; verses = [1, 2, 3, 4, 6, 7, 8, 9]
    # First of all, everybody has to know that he's here: on the beat, one after the other
    parts = cut(t['shout']); slots = [round(i * (steps - 2) / len(parts)) for i in range(len(parts))] if len(parts) > 4 else [i * beat for i in range(len(parts))]
    for i, s in enumerate(slots): fm(2, 0, s, 1.8, 50 + (7 if i + 1 == len(slots) else 0), 'RIFF', -4)
    lines.append((0, when(0, steps - 1), [(x[0], when(0, s)) for x, s in zip(parts, slots)]))
    # His voice: one note for each syllable, up where it's loud, down at the end of every second line
    CENTER = t.get('voice', 54)
    STYLE = TRACKS.index(t) % 4
    for k, line in enumerate(t['lines']):
        b = verses[k]; parts = cut(line); slots = place(parts, beat); low, tones = chord(prog[b])
        near = sorted({x + o for x in tones for o in (-24, -12, 0)}, key=lambda x: abs(x - CENTER))[:4]; near.sort()
        times = []
        for i, ((text, loud, name), s) in enumerate(zip(parts, slots)):
            end = slots[i + 1] if i + 1 < len(slots) else s + 3
            length = min(end - s, 3 if loud else 2)
            isLast = i == len(parts) - 1
            if STYLE == 0: n = near[2 if k % 2 == 0 else 0] if isLast else near[3] if loud else near[1 + i % 2]                # Up and down
            elif STYLE == 1: n = near[3 if k % 2 == 0 else 0] if isLast else near[2] if loud else near[1]                       # All on one note, and then a leap
            elif STYLE == 2: n = near[0] if isLast else near[max(3 - i * 4 // len(parts), 0)] + (12 if loud and i < 3 else 0)      # Down the stairs
            else: n = near[3] if isLast else near[min(i * 4 // len(parts), 3)]                                                    # Up the stairs
            if name:
                fm(2, b, s, .9, near[3], 'RIFF', -4); fm(2, b, s + 1, max(length - 1.1, .8), near[2], 'RIFF', -4)
            else: fm(2, b, s, length * (.92 if loud else .8), n, 'RIFF', -4 if loud else 0)
            # Something with teeth on top of what's loud
            if loud: fm(3, b, s, max(length * .6, .8), n + 12, 'BITE', 0x0a)
            times.append((text, when(b, s)))
        lines.append((when(b, slots[0]), when(b, slots[-1] + 3), times))
    for b, part in ((0, 'intro'), (5, 'middle'), (10, 'end')):
        for s, n, l in notes(t[part]):
            if b == 0: fm(3, b, s, l, n, t['lead'], 0x04); continue        # He's shouting over it
            fm(2, b, s, l, n, t['lead'], 0x00); fm(3, b, s + .4, l, n, t['lead'], 0x0c, 1)
            if t['lead'] not in ('BITE', 'RIFF'): psg(1, b, s, l, n, 0x02, 4)
    who, pattern, vol = t['comp']
    for b in range(11):
        # There can be another chord in the second half of a bar
        names = prog[b].split('|'); nlow = chord(prog[(b + 1) % 11].split('|')[0])[0]
        def at(s): return names[-1] if s >= steps // 2 else names[0]
        def degrees(name):
            low = chord(name)[0]; kinds = songkit.KINDS[re.match(r'[A-G][#b]?(.*)', name).group(1)]
            return low, {'0': 0, '1': 1, '2': 2, '3': kinds[1], '4': 5, '5': 7, '6': 9, '7': (kinds[3] if len(kinds) > 3 else 10), '8': 12, 'n': nlow - low + (1 if nlow <= low else -1)}
        line = of(t['bass'], b)
        if b == 10: line = '0.......0' + '-' * (steps - 12) + '...' if steps == 16 else '0.....0--...'
        for s, c in enumerate(line):
            low, degree = degrees(at(s))
            if c in degree:
                l = 1
                while s + l < len(line) and line[s + l] == '-': l += 1
                fm(1, b, s, l * .9 if l > 1 else .85, low + 12 + degree[c], t.get('bassist', 'BASS'), 0x02)
        rap = b not in (0, 5, 10)
        for s, c in enumerate(pattern[:steps]):
            if b == 10 and s >= steps // 2: break
            tones = chord(at(s))[1]
            if c == 'x':
                l = 1
                while s + l < len(pattern) and pattern[s + l] == '-': l += 1
                l = l * .95 if l > 1 else .8
                fm(4, b, s, l, tones[1], who, vol - 7, -1); fm(5, b, s, l, tones[2 if b % 2 else 0], who, vol - 7, 1)
            elif c.isdigit():
                fm(4, b, s, .9, tones[int(c)] + 12, who, vol - 6, -1); fm(5, b, s + .75, .9, tones[int(c)] + 12, who, vol, 1)
        for s, c in enumerate(t['squares'][:steps]):
            if b == 10 and s >= steps // 2: break
            tones = chord(at(s))[1]
            if c.isdigit():
                n = tones[int(c)] + 12
                if rap: psg(1, b, s, .8, n, 0x02, 4)
                psg(2, b, s + .75, .8, n, 0x02, 7)
            elif c == 'x' and rap:
                psg(1, b, s, .5, tones[2] + 12, 0x02, 4); psg(2, b, s, .5, tones[0] + 12, 0x02, 7)
        beatbox = t.get('late', t['drums']) if b > 5 else t['drums']
        line = of(beatbox, b)
        if b == 10: line = ('X' if 'k.......' not in line else 'k') + line[1:steps // 2] + 'L' + '.' * (steps // 2 - 1)
        for s, c in enumerate(line):
            if c != '.': song.DAC.append((when(b, s), DRUMS[c]))
        hats = of(t['hats'], b)
        for s, c in enumerate(hats):
            if c != '.' and not (b == 10 and s >= steps // 2): psg(3, b, s, .9, 0, 0x02 if c == '2' else 0x01, 4 if c == '2' else 6)
    songkit.FM, songkit.PSG, songkit.DAC, songkit.BARS, songkit.BAR, songkit.E8, songkit.VOICES = song.FM, song.PSG, song.DAC, 11, song.BAR, song.E8, song.VOICES
    return bytes(songkit.make_data()), lines, song.BAR

def make():
    songs = []; text = ['// Written by build/_3ds/music/wawaraps.py: change it there', '']
    rows = []
    for t in TRACKS:
        data, lines, bar = build(t); songs.append(data)
        text.append('static const Syllable TRACK_%d[] = {' % len(rows))
        first = 0; starts = []
        for k, (a, e, times) in enumerate(lines):
            if k + 1 < len(lines): e = min(e, lines[k + 1][0])
            starts.append((first, len(times), a, e)); first += len(times)
            text.append('\t' + ' '.join('{ %d, "%s" },' % (at, s.replace('"', '\\"')) for s, at in times))
        text.append('};')
        rows.append('\t{ "%s", %d, %d, TRACK_%d, { %s } },' % (t['title'], bar * 11, bar // 4, len(rows), ', '.join('{ %d, %d, %d, %d }' % s for s in starts)))
    text += ['static const Track TRACKS[NUM_TRACKS] = {'] + rows + ['};', '']
    head = b''; at = 4 * len(songs)
    for data in songs: head += at.to_bytes(4, 'little'); at += len(data)
    return head + b''.join(songs), '\n'.join(text), songs
if __name__ == '__main__':
    data, text, songs = make()
    open(sys.argv[1], 'wb').write(data); open(sys.argv[2], 'w').write(text)
    print(len(data), 'bytes')
    for t in TRACKS: print('%-34s %4.1f s' % (t['title'], t['q'] * 4 * t.get('beat', 4) * 11 / 60))
