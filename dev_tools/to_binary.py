import ctypes
import sys

with open("knowledge.bin", "r") as file:
    ToBin = file.read().replace("\n", " ")

nums = ToBin.split()
nums_bin = []
for item in nums:
    print(item)
    try:
        if "." in item:
            nums_bin.append(bytes(ctypes.c_float(float(item))))
        else:
            nums_bin.append(bytes(ctypes.c_uint16(int(item))))
    except ValueError:
        for letter in item:
            nums_bin.append(letter.encode("utf-8"))
        nums_bin.append(b"\x00")

with open("knowledge.bin", "wb") as file:
    for num in nums_bin:
        file.write(num)
