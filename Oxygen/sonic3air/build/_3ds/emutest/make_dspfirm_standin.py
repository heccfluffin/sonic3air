# Writes a stand-in for the 3DS sound firmware (dspfirm.cdc) for the Azahar emulator only: a valid header and one tiny
# segment of zeros - no firmware in it. Azahar imitates the sound chip itself and only checks the file's structure.
import hashlib, struct, sys
segment = bytes(16)
header = bytearray(0x300)
header[0x100:0x104] = b'DSP1'
struct.pack_into('<I', header, 0x104, 0x300 + len(segment))	# Size of the whole file
header[0x10e] = 1												# One segment
struct.pack_into('<III', header, 0x120, 0x300, 0, len(segment))	# Offset, address, size; memory type 0
header[0x120 + 16:0x120 + 48] = hashlib.sha256(segment).digest()
open(sys.argv[1], 'wb').write(bytes(header) + segment)
