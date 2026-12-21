#include "pytes_e_box_battery_text_sensor.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace pytes_e_box {

PytesEBoxBatteryTextSensor::PytesEBoxBatteryTextSensor(int bat_num) { this->bat_num_ = bat_num; }

void PytesEBoxBatteryTextSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "PytesEBox Battery Text Sensor:");
  ESP_LOGCONFIG(TAG, " Battery %d", this->bat_num_);

  LOG_TEXT_SENSOR("  ", "Base state", this->base_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Voltage state", this->voltage_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Current state", this->current_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Temperature state", this->temperature_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Barcode", this->barcode_text_sensor_);
  LOG_TEXT_SENSOR("  ", "DevType", this->dev_type_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Firm Version", this->firm_version_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Coulomb Status", this->coulomb_status_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Bat Status", this->bat_status_text_sensor_);
  LOG_TEXT_SENSOR("  ", "CMOS Status", this->cmos_status_text_sensor_);
  LOG_TEXT_SENSOR("  ", "DMOS Status", this->dmos_status_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Bat Protect ENA", this->bat_protect_ena_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Pwr Protect ENA", this->pwr_protect_ena_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Bat Events", this->bat_events_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Power Events", this->power_events_text_sensor_);
  LOG_TEXT_SENSOR("  ", "System Fault", this->system_fault_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Device Time", this->device_time_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Balance Voltage State", this->balance_voltage_state_text_sensor_);
  LOG_TEXT_SENSOR("  ", "Balance Temperature State", this->balance_temperature_state_text_sensor_);
}

void PytesEBoxBatteryTextSensor::on_battery_data(const BmsBatteryData *line) {
  if (this->bat_num_ != line->bat_num) {
    return;
  }

  this->publisher_.publish(this->base_state_text_sensor_, line->base_state);
  this->publisher_.publish(this->voltage_state_text_sensor_, line->voltage_state);
  this->publisher_.publish(this->current_state_text_sensor_, line->current_state);
  this->publisher_.publish(this->temperature_state_text_sensor_, line->temperature_state);

  this->publisher_.publish(this->barcode_text_sensor_, line->barcode);
  this->publisher_.publish(this->dev_type_text_sensor_, line->dev_type);
  this->publisher_.publish(this->firm_version_text_sensor_, line->firm_version);
  this->publisher_.publish(this->coulomb_status_text_sensor_, line->coulomb_status);
  this->publisher_.publish(this->bat_status_text_sensor_, line->bat_status);
  this->publisher_.publish(this->cmos_status_text_sensor_, line->cmos_status);
  this->publisher_.publish(this->dmos_status_text_sensor_, line->dmos_status);
  this->publisher_.publish(this->bat_protect_ena_text_sensor_, line->bat_protect_ena);
  this->publisher_.publish(this->pwr_protect_ena_text_sensor_, line->pwr_protect_ena);
  this->publisher_.publish(this->bat_events_text_sensor_, line->bat_events);
  this->publisher_.publish(this->power_events_text_sensor_, line->power_events);
  this->publisher_.publish(this->system_fault_text_sensor_, line->system_fault);
  this->publisher_.publish(this->device_time_text_sensor_, line->device_time);
  this->publisher_.publish(this->balance_voltage_state_text_sensor_, line->balance_voltage_state);
  this->publisher_.publish(this->balance_temperature_state_text_sensor_, line->balance_temperature_state);
}

void PytesEBoxBatteryTextSensor::on_cycle_end() {
  this->publisher_.end_cycle({
      this->base_state_text_sensor_,
      this->voltage_state_text_sensor_,
      this->current_state_text_sensor_,
      this->temperature_state_text_sensor_,
      this->barcode_text_sensor_,
      this->dev_type_text_sensor_,
      this->firm_version_text_sensor_,
      this->coulomb_status_text_sensor_,
      this->bat_status_text_sensor_,
      this->cmos_status_text_sensor_,
      this->dmos_status_text_sensor_,
      this->bat_protect_ena_text_sensor_,
      this->pwr_protect_ena_text_sensor_,
      this->bat_events_text_sensor_,
      this->power_events_text_sensor_,
      this->system_fault_text_sensor_,
      this->device_time_text_sensor_,
      this->balance_voltage_state_text_sensor_,
      this->balance_temperature_state_text_sensor_,
  });
}

}  // namespace pytes_e_box
}  // namespace esphome
