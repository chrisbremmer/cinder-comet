"""Exercise the original 129-byte journal layout, including a real v1 ROM
when the v1.0.0 Git tag is available. No live cartridge or user save."""
import subprocess
from pathlib import Path
from io import BytesIO
from binascii import crc_hqx
from save_test import SLOTS, boot, pending_pick, claim, PROFILE
from rom_math import PyBoy


def decode_legacy(image):
    for pos in SLOTS:
        r = image[pos:pos+129]
        assert r[0:2] == bytes((169,1))
        assert crc_hqx(r[1:127],65535)==int.from_bytes(r[127:129],"little")
    migrated = boot(image)
    assert migrated[:123]==image[4:127]
    assert not any(migrated[124:132])
    return migrated


def fixture():
    data=bytearray(pending_pick())
    for start in SLOTS:
        r = data[start:start+4096]
        r[1]=1
        r[127:129] = crc_hqx(r[1:127],65535).to_bytes(2,"little")
        r[129:]=bytes(4096-129)
        data[start:start+4096]=r
    return bytes(data)


def legacy():
    try:
        rom=subprocess.check_output(["git","show","v1.0.0:dist/cinder-comet.gbc"],stderr=subprocess.DEVNULL)
    except (FileNotFoundError,subprocess.CalledProcessError):
        print("Original tag unavailable. Testing synthetic v1 journals only.")
        return
    for mode in (0,1):
        gb=PyBoy(BytesIO(rom),window="null")
        gb.set_emulation_speed(0)
        gb.tick(165)
        if mode:
            gb.button("down",3);gb.tick(10)
        gb.button("a",3);gb.tick(42)
        if mode:
            gb.button("right",3);gb.tick(12)
            gb.button("a",3);gb.tick(44)
        gb.button("right",3);gb.tick(25)
        gb.button("a",3);gb.tick(18)
        save=BytesIO()
        gb.stop(ram_file=save)
        result=decode_legacy(save.getvalue())
        assert result[106]==2 and result[55]==1
        assert result[123]==mode
        if mode:
            assert result[118]==2 and result[115]==1
    print("PASS original v1.0.0 ROM to current ROM, Classic and Magnet Voyage in motion")


if __name__=="__main__":
    data=fixture()
    decode_legacy(data)
    paid=claim(data)
    for a,b in ((paid,data),(data,paid)):
        assert boot(a[:4096]+b[4096:])==paid[4:4+PROFILE]
    print('PASS migrated pending GRAND, exactly one payment, mixed-version mirrors')
    legacy()
