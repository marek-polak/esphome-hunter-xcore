#pragma once

#include "esphome/core/component.h"
#include "esphome/core/log.h"
#include "esphome/core/application.h"
#include "esphome/components/mqtt/mqtt_client.h"
#include <string>
#include <functional>

namespace esphome {
namespace mqtt_zone_control {

class MqttZoneControl : public Component {
 public:
  void setup() override;
  void set_mqtt_client(mqtt::MQTTClientComponent *mqtt_client) { this->mqtt_client_ = mqtt_client; }
  void set_zone_count(int zone_count) { this->zone_count_ = zone_count; }
  void set_start_zone_callback(std::function<void(int, int)> callback) { this->start_zone_callback_ = callback; }
  void set_stop_zone_callback(std::function<void(int)> callback) { this->stop_zone_callback_ = callback; }
  void set_start_program_callback(std::function<void(int)> callback) { this->start_program_callback_ = callback; }
  
  void handle_zone_command(const std::string &action, int zone, int time = 10);
  void handle_program_command(int program);
  void subscribe_to_topics();

 protected:
  mqtt::MQTTClientComponent *mqtt_client_{nullptr};
  int zone_count_{8};  // Default to 8 zones
  std::function<void(int, int)> start_zone_callback_;
  std::function<void(int)> stop_zone_callback_;
  std::function<void(int)> start_program_callback_;
  
  int active_zone_{0};  // 0 = no active zone, 1-48 = active zone number
  
  void publish_status(const std::string &message, int zone_or_program, const std::string &error = "");
  void switch_to_zone(int new_zone);
  bool validate_zone(int zone);
  bool validate_time(int time);
  bool validate_program(int program);
};

}  // namespace mqtt_zone_control
}  // namespace esphome
