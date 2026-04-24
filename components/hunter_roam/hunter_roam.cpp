#include "hunter_roam.h"
#include "esphome/core/log.h"

namespace esphome {
namespace hunter_roam {

static const char *const TAG = "hunter_roam";

void HunterRoam::setup() {
  ESP_LOGCONFIG(TAG, "Setting up HunterRoam...");
  this->pin_->setup();
  this->pin_->digital_write(false);
}

void HunterRoam::update() {
  // This is called periodically. We don't need it for this component.
}

}  // namespace hunter_roam
}  // namespace esphome
