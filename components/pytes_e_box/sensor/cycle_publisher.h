#pragma once

#include "esphome/components/sensor/sensor.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace esphome {
namespace pytes_e_box {

// Publishes values and remembers which sensors got one in the current polling
// cycle, so the others can be set to unknown when the cycle ends.
class CyclePublisher {
 public:
  // NAN means "not provided by this message" and is ignored.
  void publish(sensor::Sensor *sensor, float value) {
    if (sensor == nullptr || std::isnan(value)) {
      return;
    }
    sensor->publish_state(value);
    this->updated_.push_back(sensor);
  }

  void end_cycle(std::initializer_list<sensor::Sensor *> sensors) {
    for (sensor::Sensor *s : sensors) {
      // Sensors that are unknown already are left alone.
      if (s == nullptr || !s->has_state() || std::isnan(s->state)) {
        continue;
      }
      if (std::find(this->updated_.begin(), this->updated_.end(), s) == this->updated_.end()) {
        s->publish_state(NAN);
      }
    }
    this->updated_.clear();
  }

 protected:
  std::vector<sensor::Sensor *> updated_;
};

}  // namespace pytes_e_box
}  // namespace esphome
