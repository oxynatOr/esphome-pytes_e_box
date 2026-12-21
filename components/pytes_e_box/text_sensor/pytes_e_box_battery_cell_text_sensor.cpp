#include "pytes_e_box_battery_cell_text_sensor.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace pytes_e_box {

PytesEBoxBatteryCellTextSensor::PytesEBoxBatteryCellTextSensor(int bat_num, int cell_num) {
  this->bat_num_ = bat_num;
  this->cell_num_ = cell_num;
}

void PytesEBoxBatteryCellTextSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "PytesEBox BatteryCell Text Sensor:");
  ESP_LOGCONFIG(TAG, " Battery %d", this->bat_num_);
  ESP_LOGCONFIG(TAG, " Cell %d", this->cell_num_);

  LOG_TEXT_SENSOR("  ", "Cell Base State", this->base_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Cell Voltage State", this->voltage_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Cell Current State", this->current_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Cell Temperature State", this->temperature_state_text_sensor_);
}

void PytesEBoxBatteryCellTextSensor::on_cell_data(const BmsCellData *line) {
  if (this->bat_num_ != line->bat_num) {
    return;
  }
  if (this->cell_num_ != line->cell_num) {
    return;
  }

  this->publisher_.publish(this->base_state_text_sensor_, line->base_state);
  this->publisher_.publish(this->voltage_state_text_sensor_, line->voltage_state);
  this->publisher_.publish(this->current_state_text_sensor_, line->current_state);
  this->publisher_.publish(this->temperature_state_text_sensor_, line->temperature_state);
}

void PytesEBoxBatteryCellTextSensor::on_cycle_end() {
  this->publisher_.end_cycle({
      this->base_state_text_sensor_,
      this->voltage_state_text_sensor_,
      this->current_state_text_sensor_,
      this->temperature_state_text_sensor_,
  });
}

}  // namespace pytes_e_box
}  // namespace esphome
