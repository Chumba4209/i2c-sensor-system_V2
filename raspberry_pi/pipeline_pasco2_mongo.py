

import smbus2
import time
from pymongo import MongoClient
from datetime import datetime, timezone

#  I2C config 
SLAVE_ADDR = 0x11   # Slave 2 — PAS CO2

#  MongoDB Atlas config 
MONGO_URI   = "mongodb+srv://pimaster:Cycy12345.@sensorcluster.u4bkfgw.mongodb.net/?appName=SensorCluster"
DB_NAME     = "CO2_Meter"
COLLECTION  = "pasco2"   # separate collection from SGP30 (sgp30)

#  Connect to Atlas  
try:
    client     = MongoClient(MONGO_URI, serverSelectionTimeoutMS=10000)
    db         = client[DB_NAME]
    collection = db[COLLECTION]
    # Verify connection
    client.server_info()
    print(f"[MongoDB] Connected to Atlas | DB: {DB_NAME} | Collection: {COLLECTION}")
except Exception as e:
    print(f"[MongoDB] Connection failed: {e}")
    exit(1)

#  Read CO2 from ESP32-C3 Slave 2 via I2C  
def read_co2():
    try:
        bus   = smbus2.SMBus(1)
        write = smbus2.i2c_msg.write(SLAVE_ADDR, [0x01])
        read  = smbus2.i2c_msg.read(SLAVE_ADDR, 2)
        bus.i2c_rdwr(write, read)
        data  = list(read)
        bus.close()
        return (data[0] << 8) | data[1]
    except Exception as e:
        print(f"[I2C] Error reading Slave 2: {e}")
        return None

#  Insert CO2 reading into MongoDB  
def push_to_mongo(co2):
    try:
        doc = {
            "timestamp": datetime.now(timezone.utc),
            "sensor":    "XENSIV_PAS_CO2",
            "node":      "slave_0x11",
            "co2_ppm":   co2
        }
        result = collection.insert_one(doc)
        print(f"[MongoDB] Inserted document ID: {result.inserted_id}")
    except Exception as e:
        print(f"[MongoDB] Error: {e}")

#  Main loop 
print("\nPAS CO2 → MongoDB Atlas pipeline running...")
print(f"Slave: 0x{SLAVE_ADDR:02X} | Collection: {COLLECTION}")
print("Pushing every 15 seconds. Press Ctrl+C to stop.\n")

while True:
    co2 = read_co2()
    if co2 is not None:
        print(f"[I2C] CO2: {co2} ppm")
        push_to_mongo(co2)
    time.sleep(15)
