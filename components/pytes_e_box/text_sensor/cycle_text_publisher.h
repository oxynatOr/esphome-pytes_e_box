#pragma once

#include "esphome/components/text_sensor/text_sensor.h"

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

namespace esphome {
namespace pytes_e_box {

// Text counterpart of CyclePublisher: texts not received in a polling cycle are
// set to "unknown", which Home Assistant treats like a missing value.
class CycleTextPublisher {
 public:
  // Empty means "not provided by this message" and is ignored.
  void publish(text_sensor::TextSensor *sensor, const std::string &value) {
    if (sensor == nullptr || value.empty()) {
      return;
    }
    sensor->publish_state(value);
    this->updated_.push_back(sensor);
  }

  void end_cycle(std::initializer_list<text_sensor::TextSensor *> sensors) {
    for (text_sensor::TextSensor *s : sensors) {
      // Sensors that are unknown already are left alone.
      if (s == nullptr || !s->has_state() || s->state == UNKNOWN) {
        continue;
      }
      if (std::find(this->updated_.begin(), this->updated_.end(), s) == this->updated_.end()) {
        s->publish_state(UNKNOWN);
      }
    }
    this->updated_.clear();
  }

 protected:
  static constexpr const char *UNKNOWN = "unknown";
  std::vector<text_sensor::TextSensor *> updated_;
};

}  // namespace pytes_e_box
}  // namespace esphome
