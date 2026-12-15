# Extracts the arm64 slice of a universal (fat) Mach-O, like
# `lipo -thin arm64`, for systems without lipo. A file that is already a
# single slice is copied as it is.
#
# usage: python3 -I thin_macho.py <universal Mach-O> <out>
import shutil
import struct
import sys

CPU_TYPE_ARM64 = 0x0100000C

src, dst = sys.argv[1], sys.argv[2]
with open(src, "rb") as f:
    data = f.read()
magic = struct.unpack(">I", data[:4])[0]
if magic not in (0xCAFEBABE, 0xCAFEBABF):  # FAT_MAGIC, FAT_MAGIC_64
    shutil.copyfile(src, dst)
    sys.exit(0)
wide = magic == 0xCAFEBABF
count = struct.unpack(">I", data[4:8])[0]
pos = 8
for _ in range(count):
    if wide:
        cpu, _sub, offset, size, _align, _reserved = struct.unpack(">iiQQII", data[pos:pos + 32])
        pos += 32
    else:
        cpu, _sub, offset, size, _align = struct.unpack(">iiIII", data[pos:pos + 20])
        pos += 20
    if cpu == CPU_TYPE_ARM64:
        with open(dst, "wb") as f:
            f.write(data[offset:offset + size])
        print(f"arm64 slice: {size} bytes at {offset:#x}")
        sys.exit(0)
sys.exit("no arm64 slice")
