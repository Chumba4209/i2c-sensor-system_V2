
#include <Arduino.h>
#include "driver/i2c.h"
#include <SoftWire.h>
#include <AsyncDelay.h>

//  Pi-facing I2C (hardware slave)  
#define SLAVE_ADDR      0x10
#define SDA_SLAVE       6
#define SCL_SLAVE       7
#define I2C_SLAVE_PORT  I2C_NUM_0
#define BUF_SIZE        128

// SGP30-facing I2C (software master)  SDA_MASTER      8
#define SCL_MASTER      10
#define SGP30_ADDR      0x58

SoftWire sw(SDA_MASTER, SCL_MASTER);
char swTxBuf[8];
char swRxBuf[8];

// Latest eCO2 reading — updated every 1 second
uint16_t eco2 = 400;

//  SGP30 helpers 
void sgp30_write(uint16_t cmd) {
    sw.beginTransmission(SGP30_ADDR);
    sw.write((uint8_t)(cmd >> 8));
    sw.write((uint8_t)(cmd & 0xFF));
    sw.endTransmission();
}

void sgp30_read(uint8_t *out, size_t len) {
    sw.requestFrom((uint8_t)SGP30_ADDR, (uint8_t)len);
    for (size_t i = 0; i < len; i++) {
        out[i] = sw.read();
    }
}

// 
void setup() {
    Serial.begin(115200);
    delay(3000);
    Serial.println("[SLAVE1] Booting...");

    // ── Hardware I2C slave (Pi-facing) 
    i2c_config_t slave_conf = {};
    slave_conf.mode                = I2C_MODE_SLAVE;
    slave_conf.sda_io_num          = (gpio_num_t)SDA_SLAVE;
    slave_conf.scl_io_num          = (gpio_num_t)SCL_SLAVE;
    slave_conf.sda_pullup_en       = GPIO_PULLUP_ENABLE;
    slave_conf.scl_pullup_en       = GPIO_PULLUP_ENABLE;
    slave_conf.slave.addr_10bit_en = 0;
    slave_conf.slave.slave_addr    = SLAVE_ADDR;

    esp_err_t err;
    err = i2c_param_config(I2C_SLAVE_PORT, &slave_conf);
    Serial.printf("[SLAVE1] i2c_param_config: %s\n", esp_err_to_name(err));

    err = i2c_driver_install(I2C_SLAVE_PORT, I2C_MODE_SLAVE, BUF_SIZE, BUF_SIZE, 0);
    Serial.printf("[SLAVE1] i2c_driver_install: %s\n", esp_err_to_name(err));

    Serial.printf("[SLAVE1] Listening at 0x%02X | SDA=GPIO%d SCL=GPIO%d\n",
                  SLAVE_ADDR, SDA_SLAVE, SCL_SLAVE);

    // ── Software I2C master (SGP30-facing) 
    sw.setTxBuffer(swTxBuf, sizeof(swTxBuf));
    sw.setRxBuffer(swRxBuf, sizeof(swRxBuf));
    sw.setDelay_us(5);
    sw.begin();
    Serial.println("[SLAVE1] Software I2C master ready | SDA=GPIO8 SCL=GPIO10");

    // ── Init SGP30 
    sgp30_write(0x2003);
    Serial.println("[SGP30] Init sent — warming up (15s)...");
    delay(15000);
    Serial.println("[SGP30] Ready");
}

// 
void loop() {
    // ── Poll SGP30 every second 
    sgp30_write(0x2008);        // Measure Air Quality command
    delay(12);                  // SGP30 needs 12ms to prepare response
    uint8_t buf[6];
    sgp30_read(buf, 6);         // eCO2(2B) + CRC + TVOC(2B) + CRC
    eco2 = (buf[0] << 8) | buf[1];
    Serial.printf("[SGP30] eCO2: %d ppm\n", eco2);

    //  Serve Pi requests 
    uint8_t cmd;
    int len = i2c_slave_read_buffer(I2C_SLAVE_PORT, &cmd, 1, pdMS_TO_TICKS(10));
    if (len > 0) {
        Serial.printf("[SLAVE1] Received command: 0x%02X\n", cmd);
        if (cmd == 0x01) {
            uint8_t response[2] = {
                (uint8_t)(eco2 >> 8),
                (uint8_t)(eco2 & 0xFF)
            };
            i2c_slave_write_buffer(I2C_SLAVE_PORT, response, 2, pdMS_TO_TICKS(100));
            Serial.printf("[SLAVE1] Sent eCO2=%d to Pi\n", eco2);
        }
    }

    delay(988);   // remainder of 1-second loop
}
