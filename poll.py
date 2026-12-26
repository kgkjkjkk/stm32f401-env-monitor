"""python poll.py PORT > readings.csv   (requires pyserial for real I/O)"""
import struct
import sys
import time


def crc(data):
    c = 65535
    for b in data:
        c ^= b
        for _ in range(8):
            c = (c >> 1) ^ (0xa001 if c & 1 else 0)
    return c


def packet(data):
    return data + struct.pack("<H", crc(data))


def parse(data):
    if len(data) != 15 or data[:3] != bytes([1, 4, 10]) or crc(data):
        raise ValueError("invalid response")
    status, temp, humidity, seq = struct.unpack(">HhHI", data[3:-2])
    return (seq, status, temp/100, humidity/100) if status == 1 else (seq, status, "", "")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        assert crc(b"123456789") == 0x4b37
        assert parse(packet(b"\x01\x04\x0a" + struct.pack(">HhHI", 1, -125, 5010, 7))) == (7, 1, -1.25, 50.1)
        print("PASS: Python RTU parser")
    else:
        import serial
        with serial.Serial(sys.argv[1], 9600, parity="E", timeout=.5) as port:
            print("unix,sequence,status,temp_c,rh_pct")
            deadline = time.monotonic() + 86400
            while time.monotonic() < deadline:
                port.write(packet(bytes([1,4,0,0,0,5])))
                try:
                    row = parse(port.read(15))
                except ValueError:
                    row = ("", "INVALID", "", "")
                print(time.time(), *row, sep=",", flush=True)
                time.sleep(1)
