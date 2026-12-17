"""Header, checksum and direct ROM DMA preconditions for the linked image."""
from hashlib import sha256
from rom_math import SYM, ROM

assert ROM[0x134:0x13f]==b'CINDERCOMET'
assert ROM[0x143]==0xc0
assert ROM[0x147:0x14a]==bytes((0x1b,4,2)),ROM[0x147:0x14a]
assert len(ROM)==524288
assert (sum(ROM[0x134:0x14e])+25)&255==0
assert (sum(ROM[:0x14e])+sum(ROM[0x150:]))&65535==int.from_bytes(ROM[0x14e:0x150],'big')
for symbol in ['icons','typeface','flecks','huge','special','junction_pic','jackpot_pic','cabinet_pic','ignition_pic','overdrive_pic','atlas_pic','rival_pic','nova_pic','faces','ranks','relics','fire']:
    assert SYM[symbol]&15==0,symbol
assert max(x for x in SYM.values() if 0xc000<=x<0xe000 and x!=0xd000)<0xd000
print('PASS 512 KiB CGB-only MBC5 RAM battery, 8 KiB SRAM, aligned art and checksums',sha256(ROM).hexdigest())
