import smbus2
import time

SLAVE_ADDR = 0x11   # Slave 2 — PAS CO2

def read_co2():
    """Send command 0x01 to Slave 2, read back 2 bytes (CO2 ppm big-endian)."""
    bus   = smbus2.SMBus(1)
    write = smbus2.i2c_msg.write(SLAVE_ADDR, [0x01])
    read  = smbus2.i2c_msg.read(SLAVE_ADDR, 2)
    bus.i2c_rdwr(write, read)
    data = list(read)
    bus.close()
    return (data[0] << 8) | data[1]

print(f"Reading CO2 from Slave 2 (PAS CO2) at I2C address 0x{SLAVE_ADDR:02X}...\n")

try:
    while True:
        co2 = read_co2()
        print(f"CO2: {co2} ppm")
        time.sleep(10)   # PAS CO2 updates every ~10 seconds

except KeyboardInterrupt:
    print("\nStopped.")

except Exception as e:
    print(f"Error: {e}")
