#pragma once
// Just enough of the ESPHome API to run the component on a PC, see tests/run.sh.
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <optional>
#include <string>

extern uint32_t fake_millis;

namespace esphome {

inline uint32_t millis() { return fake_millis; }

using std::optional;
using std::to_string;

template<typename T> optional<T> parse_number(const std::string &str) {
  char *end = nullptr;
  long value = strtol(str.c_str(), &end, 10);
  if (str.empty() || *end != '\0')
    return {};
  return static_cast<T>(value);
}

namespace setup_priority {
static const float DATA = 600.0f;
}

class Component {
 public:
  virtual ~Component() = default;
  virtual void setup() {}
  virtual void loop() {}
  virtual void dump_config() {}
  virtual float get_setup_priority() const { return 0; }
  bool is_failed() const { return false; }
};
class PollingComponent : public Component {
 public:
  virtual void update() = 0;
};

namespace sensor {
class Sensor {
 public:
  float state{NAN};
  bool has_state() const { return this->has_state_; }
  void publish_state(float value) {
    this->state = value;
    this->has_state_ = true;
  }

 protected:
  bool has_state_{false};
};
}  // namespace sensor

namespace text_sensor {
class TextSensor {
 public:
  std::string state;
  bool has_state() const { return this->has_state_; }
  void publish_state(const std::string &value) {
    this->state = value;
    this->has_state_ = true;
  }

 protected:
  bool has_state_{false};
};
}  // namespace text_sensor

namespace binary_sensor {
class BinarySensor {
 public:
  bool state{false};
  void publish_state(bool value) { this->state = value; }
};
}  // namespace binary_sensor

namespace uart {
class UARTDevice {
 public:
  std::deque<uint8_t> rx;
  std::function<void(const std::string &)> on_command;

  int available() { return (int) this->rx.size(); }
  int read() {
    if (this->rx.empty())
      return -1;
    uint8_t byte = this->rx.front();
    this->rx.pop_front();
    return byte;
  }
  bool read_byte(uint8_t *byte) { return this->read_array(byte, 1); }
  bool read_array(uint8_t *data, size_t len) {
    if (this->rx.size() < len)
      return false;
    for (size_t i = 0; i < len; i++)
      data[i] = (uint8_t) this->read();
    return true;
  }
  void flush() {}
  void write_str(const char *str) {
    for (; *str != '\0'; str++) {
      if (*str != '\n') {
        this->tx_line_ += *str;
        continue;
      }
      std::string line;
      line.swap(this->tx_line_);
      if (this->on_command)
        this->on_command(line);
    }
  }

 protected:
  std::string tx_line_;
};
}  // namespace uart
}  // namespace esphome

#define SUB_SENSOR(name) \
 protected: \
  esphome::sensor::Sensor *name##_sensor_{nullptr}; \
\
 public: \
  void set_##name##_sensor(esphome::sensor::Sensor *sensor) { this->name##_sensor_ = sensor; }
#define SUB_TEXT_SENSOR(name) \
 protected: \
  esphome::text_sensor::TextSensor *name##_text_sensor_{nullptr}; \
\
 public: \
  void set_##name##_text_sensor(esphome::text_sensor::TextSensor *sensor) { this->name##_text_sensor_ = sensor; }
#define SUB_BINARY_SENSOR(name) \
 protected: \
  esphome::binary_sensor::BinarySensor *name##_binary_sensor_{nullptr}; \
\
 public: \
  void set_##name##_binary_sensor(esphome::binary_sensor::BinarySensor *sensor) { \
    this->name##_binary_sensor_ = sensor; \
  }

__attribute__((format(printf, 2, 3))) inline void stub_log(const char *tag, const char *format, ...) {}
#define ESP_LOGE(...) stub_log(__VA_ARGS__)
#define ESP_LOGW(...) stub_log(__VA_ARGS__)
#define ESP_LOGI(...) stub_log(__VA_ARGS__)
#define ESP_LOGD(...) stub_log(__VA_ARGS__)
#define ESP_LOGV(...) stub_log(__VA_ARGS__)
#define ESP_LOGVV(...) stub_log(__VA_ARGS__)
#define ESP_LOGCONFIG(...) stub_log(__VA_ARGS__)
#define LOG_SENSOR(prefix, type, obj)
#define LOG_TEXT_SENSOR(prefix, type, obj)
#define LOG_BINARY_SENSOR(prefix, type, obj)
#define LOG_UPDATE_INTERVAL(component)
