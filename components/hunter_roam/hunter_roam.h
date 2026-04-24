#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <vector>

namespace esphome {
namespace hunter_roam {

#define START_INTERVAL 900
#define SHORT_INTERVAL 208
#define LONG_INTERVAL 1875

class HunterRoam : public PollingComponent {
 public:
  HunterRoam() : PollingComponent(15000) {}

  void set_pin(GPIOPin *pin) { this->pin_ = pin; }
  
  void setup() override;
  void update() override;

  void start_zone(uint8_t zone, uint8_t time) {
    ESP_LOGD("hunter_roam", "Starting zone %d for %d minutes", zone, time);
    std::vector<uint8_t> buffer = {0xff,0x00,0x00,0x00,0x10,0x00,0x00,0x04,0x00,0x00,0x01,0x00,0x01,0xb8,0x3f};

    if (zone < 1 || zone > 8) return;
    if (time > 240) return;

    if (zone > 12) {
        hunter_bitfield(buffer, 9, 0x1, 2);
    } else {
        hunter_bitfield(buffer, 9, 0x2, 2);
    }

    hunter_bitfield(buffer, 23, zone + 0x17, 7);
    hunter_bitfield(buffer, 36, zone + 0x17, 7);
    hunter_bitfield(buffer, 49, zone + 0x23, 7);
    hunter_bitfield(buffer, 62, zone + 0x23, 7);
    hunter_bitfield(buffer, 75, zone + 0x2f, 7);
    hunter_bitfield(buffer, 88, zone + 0x2f, 7);

    hunter_bitfield(buffer, 31, time, 4);
    hunter_bitfield(buffer, 44, time >> 4, 4);
    hunter_bitfield(buffer, 57, time, 4);
    hunter_bitfield(buffer, 70, time >> 4, 4);
    hunter_bitfield(buffer, 83, time, 4);
    hunter_bitfield(buffer, 96, time >> 4, 4);

    hunter_bitfield(buffer, 109, zone - 1, 4);

    write_bus(buffer, true);
  }

  void stop_zone(uint8_t zone) {
    ESP_LOGD("hunter_roam", "Stopping zone %d", zone);
    start_zone(zone, 0);
  }

  void start_program(uint8_t num) {
    ESP_LOGD("hunter_roam", "Starting program %d", num);
    std::vector<uint8_t> buffer = {0xff, 0x40, 0x03, 0x96, 0x09 ,0xbd ,0x7f};
    if (num < 1 || num > 4) return;

    hunter_bitfield(buffer, 31, num - 1, 2);
    write_bus(buffer, false);
  }

 protected:
  GPIOPin *pin_;
  
  void hunter_bitfield(std::vector<uint8_t> &bits, uint8_t pos, uint8_t val, uint8_t len) {
    while (len > 0) {
        if (val & 0x1) {
            bits[pos / 8] = bits[pos / 8] | (0x80 >> (pos % 8));
        } else {
            bits[pos / 8] = bits[pos / 8] & ~(0x80 >> (pos % 8));
        }
        len--;
        val = val >> 1;
        pos++;
    }
  }

  void write_bus(std::vector<uint8_t> buffer, bool extrabit) {
    this->pin_->digital_write(true);
    
    // Use busy loops for the reset sequence to prevent ESPHome background 
    // tasks from stretching these delays and breaking the strict protocol timing.
    uint32_t reset_start = millis();
    while (millis() - reset_start < 325) {}

    this->pin_->digital_write(false);
    
    uint32_t gap_start = millis();
    while (millis() - gap_start < 65) {}

    uint32_t start_pulse = micros();
    {
      noInterrupts();
      this->pin_->digital_write(true);
      delayMicroseconds(START_INTERVAL);
      this->pin_->digital_write(false);
      interrupts();
    }
    while ((micros() - start_pulse) < (START_INTERVAL + SHORT_INTERVAL));

    for (auto &sendByte : buffer) {
        for (uint8_t inner = 0; inner < 8; inner++) {
            (sendByte & 0x80) ? send_high() : send_low();
            sendByte <<= 1;
        }
    }

    if (extrabit) {
        send_high();
    }

    send_low();
  }

  void send_low() {
    uint32_t start = micros();
    {
      noInterrupts();
      this->pin_->digital_write(true);
      delayMicroseconds(SHORT_INTERVAL);
      this->pin_->digital_write(false);
      interrupts();
    }
    while ((micros() - start) < (SHORT_INTERVAL + LONG_INTERVAL));
  }

  void send_high() {
    uint32_t start = micros();
    {
      noInterrupts();
      this->pin_->digital_write(true);
      delayMicroseconds(LONG_INTERVAL);
      this->pin_->digital_write(false);
      interrupts();
    }
    while ((micros() - start) < (SHORT_INTERVAL + LONG_INTERVAL));
  }
};

}  // namespace hunter_roam
}  // namespace esphome
