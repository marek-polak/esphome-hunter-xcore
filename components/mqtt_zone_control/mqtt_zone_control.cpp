#include "mqtt_zone_control.h"
#include "esphome/core/log.h"

namespace esphome {
namespace mqtt_zone_control {

static const char *const TAG = "mqtt_zone_control";

void MqttZoneControl::setup() {
  ESP_LOGI(TAG, "Setting up MQTT Zone Control component");
  this->subscribe_to_topics();
}

void MqttZoneControl::subscribe_to_topics() {
  if (!this->mqtt_client_) {
    ESP_LOGW(TAG, "MQTT client not set, cannot subscribe to topics");
    return;
  }

  // Use the configured zone count
  ESP_LOGI(TAG, "Subscribing to MQTT topics for %d zones", this->zone_count_);

  // Subscribe to zone topics with wildcard
  for (int zone = 1; zone <= this->zone_count_; zone++) {
    std::string topic = "hunter-xcore/zone/" + std::to_string(zone);
    this->mqtt_client_->subscribe_json(topic, [this, zone](const std::string &topic, JsonObject payload) {
      ESP_LOGI(TAG, "MQTT command received for zone %d", zone);
      
      if (payload["action"].is<const char*>()) {
        std::string action = payload["action"];
        int time = payload["time"] | 10;
        ESP_LOGI(TAG, "Processing command: action=%s, zone=%d, time=%d", action.c_str(), zone, time);
        
        this->handle_zone_command(action, zone, time);
      } else {
        ESP_LOGW(TAG, "Invalid MQTT message format - missing required 'action' field");
      }
    });
  }

  // Subscribe to program topic
  this->mqtt_client_->subscribe_json("hunter-xcore/program", [this](const std::string &topic, JsonObject payload) {
    ESP_LOGI(TAG, "MQTT program command received");
    
    if (payload["program"].is<int>()) {
      int program = payload["program"];
      ESP_LOGI(TAG, "Processing program command: program=%d", program);
      
      this->handle_program_command(program);
    } else {
      ESP_LOGW(TAG, "Invalid MQTT program message format - missing required 'program' field");
    }
  });
}

void MqttZoneControl::handle_zone_command(const std::string &action, int zone, int time) {
  ESP_LOGI(TAG, "Handling zone command: %s for zone %d", action.c_str(), zone);
  
  if (action == "start") {
    ESP_LOGI(TAG, "Received START for zone %d, time %d mins", zone, time);
    
    // Validate zone and time
    if (!validate_zone(zone)) {
      publish_status("Error: Invalid zone " + std::to_string(zone) + ". Valid range: 1-8", zone, "INVALID_ZONE");
      return;
    }
    if (!validate_time(time)) {
      publish_status("Error: Invalid time " + std::to_string(time) + ". Maximum: 240 minutes", zone, "INVALID_TIME");
      return;
    }
    
    // Stop any currently active zone if different from the requested zone
    switch_to_zone(zone);
    
    // Call hunter_roam start_zone method via callback
    if (this->start_zone_callback_) {
      this->start_zone_callback_(zone, time);
    }
    
    // Update active zone tracking
    this->active_zone_ = zone;
    ESP_LOGI(TAG, "Zone %d is now active", zone);
    
    // Send success status
    publish_status("Start zone " + std::to_string(zone) + " for " + std::to_string(time) + " minutes.", zone);
    
  } else if (action == "stop") {
    ESP_LOGI(TAG, "Received STOP for zone %d", zone);
    
    // Validate zone
    if (!validate_zone(zone)) {
      publish_status("Error: Invalid zone " + std::to_string(zone) + ". Valid range: 1-8", zone, "INVALID_ZONE");
      return;
    }
    
    // Check if zone is actually active
    if (this->active_zone_ != zone) {
      if (this->active_zone_ == 0) {
        ESP_LOGW(TAG, "Cannot stop zone %d - no zone is currently active", zone);
        publish_status("Error: Cannot stop zone " + std::to_string(zone) + " - no zone is currently active", zone, "NO_ACTIVE_ZONE");
      } else {
        ESP_LOGW(TAG, "Cannot stop zone %d - zone %d is currently active", zone, this->active_zone_);
        publish_status("Error: Cannot stop zone " + std::to_string(zone) + " - zone " + std::to_string(this->active_zone_) + " is currently active", zone, "WRONG_ACTIVE_ZONE");
      }
      return;
    }
    
    // Call hunter_roam stop_zone method via callback
    if (this->stop_zone_callback_) {
      this->stop_zone_callback_(zone);
    }
    
    // Clear active zone tracking
    this->active_zone_ = 0;
    ESP_LOGI(TAG, "Zone %d stopped, no zone is now active", zone);
    
    // Send success status
    publish_status("Stop zone " + std::to_string(zone) + ".", zone);
  } else {
    ESP_LOGW(TAG, "Unknown action: %s", action.c_str());
    publish_status("Error: Unknown action " + action, zone, "UNKNOWN_ACTION");
  }
}

void MqttZoneControl::handle_program_command(int program) {
  ESP_LOGI(TAG, "Handling program command for program %d", program);
  
  // Validate program
  if (!validate_program(program)) {
    publish_status("Error: Invalid program " + std::to_string(program) + ". Valid range: 1-4", program, "INVALID_PROGRAM");
    return;
  }
  
  // Stop any currently active zone before starting program
  if (this->active_zone_ > 0) {
    ESP_LOGI(TAG, "Stopping active zone %d before starting program %d", this->active_zone_, program);
    if (this->stop_zone_callback_) {
      this->stop_zone_callback_(this->active_zone_);
    }
    publish_status("Auto-stopped zone " + std::to_string(this->active_zone_) + " to start program " + std::to_string(program), this->active_zone_);
    this->active_zone_ = 0;
  }
  
  // Call hunter_roam start_program method via callback
  if (this->start_program_callback_) {
    this->start_program_callback_(program);
  }
  
  // Send success status
  publish_status("Start program " + std::to_string(program) + ".", program);
}

void MqttZoneControl::switch_to_zone(int new_zone) {
  if (this->active_zone_ > 0 && this->active_zone_ != new_zone) {
    ESP_LOGI(TAG, "Switching from active zone %d to zone %d", this->active_zone_, new_zone);
    
    // Stop the active zone via callback before starting the new one
    if (this->stop_zone_callback_) {
      this->stop_zone_callback_(this->active_zone_);
    }
    
    publish_status("Auto-stopped zone " + std::to_string(this->active_zone_) + " to start zone " + std::to_string(new_zone), this->active_zone_);
    
    // Clear active zone (will be set to new zone in calling function)
    this->active_zone_ = 0;
  }
}

void MqttZoneControl::publish_status(const std::string &message, int zone_or_program, const std::string &error) {
  if (this->mqtt_client_ == nullptr) return;
  
  std::string device_name = App.get_name();
  std::string topic = device_name + "/result";
  
  std::string payload = "{\"message\":\"" + message + "\",\"target\":" + std::to_string(zone_or_program);
  if (!error.empty()) {
    payload += ",\"error\":\"" + error + "\"";
  }
  payload += "}";
  
  this->mqtt_client_->publish(topic, payload);
}

bool MqttZoneControl::validate_zone(int zone) {
  return zone >= 1 && zone <= 8;
}

bool MqttZoneControl::validate_time(int time) {
  return time > 0 && time <= 240;
}

bool MqttZoneControl::validate_program(int program) {
  return program >= 1 && program <= 4;
}

}  // namespace mqtt_zone_control
}  // namespace esphome
