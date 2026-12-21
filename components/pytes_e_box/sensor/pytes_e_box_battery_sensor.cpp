#include "pytes_e_box_battery_sensor.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <cmath>

namespace esphome {
namespace pytes_e_box {

PytesEBoxBatterySensor::PytesEBoxBatterySensor(int bat_num) { this->bat_num_ = bat_num; }

void PytesEBoxBatterySensor::dump_config() {
  ESP_LOGCONFIG(TAG, "PytesEBox Battery Sensor:");
  ESP_LOGCONFIG(TAG, " Battery %d", this->bat_num_);

  LOG_SENSOR("  ", "Voltage", this->voltage_sensor_);
  LOG_SENSOR("  ", "Current", this->current_sensor_);
  LOG_SENSOR("  ", "Temperature", this->temperature_sensor_);
  LOG_SENSOR("  ", "Temperature low", this->temperature_low_sensor_);
  LOG_SENSOR("  ", "Temperature high", this->temperature_high_sensor_);
  LOG_SENSOR("  ", "MOS Temperature", this->mos_temperature_sensor_);
  LOG_SENSOR("  ", "Voltage low", this->voltage_low_sensor_);
  LOG_SENSOR("  ", "Voltage high", this->voltage_high_sensor_);
  LOG_SENSOR("  ", "Coulomb", this->coulomb_sensor_);

  LOG_SENSOR("  ", "SOC Voltage", this->soc_voltage_sensor_);
  LOG_SENSOR("  ", "Total Coulomb", this->total_coulomb_sensor_);
  LOG_SENSOR("  ", "Real Coulomb", this->real_coulomb_sensor_);
  LOG_SENSOR("  ", "Total Power In", this->total_power_in_sensor_);
  LOG_SENSOR("  ", "Total Power Out", this->total_power_out_sensor_);
  LOG_SENSOR("  ", "Work Status", this->work_status_sensor_);
  LOG_SENSOR("  ", "Cell Count", this->cell_count_sensor_);
  LOG_SENSOR("  ", "Power", this->power_sensor_);
  LOG_SENSOR("  ", "Cell Voltage Min", this->cell_voltage_min_sensor_);
  LOG_SENSOR("  ", "Cell Voltage Max", this->cell_voltage_max_sensor_);
  LOG_SENSOR("  ", "Cell Voltage Delta", this->cell_voltage_delta_sensor_);
}

void PytesEBoxBatterySensor::on_battery_data(const BmsBatteryData *line) {
  if (this->bat_num_ != line->bat_num) {
    return;
  }

  this->publisher_.publish(this->voltage_sensor_, line->voltage / 1000.0f);
  this->publisher_.publish(this->current_sensor_, line->current / 1000.0f);
  this->publisher_.publish(this->temperature_sensor_, line->temperature / 1000.0f);
  this->publisher_.publish(this->temperature_low_sensor_, line->temperature_low / 1000.0f);
  this->publisher_.publish(this->temperature_high_sensor_, line->temperature_high / 1000.0f);
  this->publisher_.publish(this->mos_temperature_sensor_, line->mos_temperature / 1000.0f);
  this->publisher_.publish(this->voltage_low_sensor_, line->voltage_low / 1000.0f);
  this->publisher_.publish(this->voltage_high_sensor_, line->voltage_high / 1000.0f);
  this->publisher_.publish(this->coulomb_sensor_, line->coulomb);

  this->publisher_.publish(this->soc_voltage_sensor_, line->soc_voltage / 1000.0f);
  this->publisher_.publish(this->total_coulomb_sensor_, line->total_coulomb / 3600000.0f);
  this->publisher_.publish(this->real_coulomb_sensor_, line->real_coulomb / 1000.0f);
  this->publisher_.publish(this->total_power_in_sensor_, line->total_power_in / 3600.0f);
  this->publisher_.publish(this->total_power_out_sensor_, line->total_power_out / 3600.0f);
  this->publisher_.publish(this->work_status_sensor_, line->work_status);
  this->publisher_.publish(this->cell_count_sensor_, line->cell_count);
  this->publisher_.publish(this->power_sensor_, (line->voltage / 1000.0f) * (line->current / 1000.0f));
}

void PytesEBoxBatterySensor::on_cell_data(const BmsCellData *line) {
  if (this->bat_num_ != line->bat_num || std::isnan(line->voltage)) {
    return;
  }
  if (std::isnan(this->cell_min_mv_) || line->voltage < this->cell_min_mv_) {
    this->cell_min_mv_ = line->voltage;
  }
  if (std::isnan(this->cell_max_mv_) || line->voltage > this->cell_max_mv_) {
    this->cell_max_mv_ = line->voltage;
  }
}

void PytesEBoxBatterySensor::on_cell_batch_complete(int bat_num) {
  if (this->bat_num_ != bat_num) {
    return;
  }
  this->publisher_.publish(this->cell_voltage_min_sensor_, this->cell_min_mv_ / 1000.0f);
  this->publisher_.publish(this->cell_voltage_max_sensor_, this->cell_max_mv_ / 1000.0f);
  this->publisher_.publish(this->cell_voltage_delta_sensor_, (this->cell_max_mv_ - this->cell_min_mv_) / 1000.0f);
  this->cell_min_mv_ = NAN;
  this->cell_max_mv_ = NAN;
}

void PytesEBoxBatterySensor::on_cycle_end() {
  // Drop a partial min/max left over from an aborted "bat N" readout.
  this->cell_min_mv_ = NAN;
  this->cell_max_mv_ = NAN;
  this->publisher_.end_cycle({
      this->voltage_sensor_,        this->current_sensor_,         this->temperature_sensor_,
      this->temperature_low_sensor_, this->temperature_high_sensor_, this->mos_temperature_sensor_,
      this->voltage_low_sensor_,    this->voltage_high_sensor_,    this->coulomb_sensor_,
      this->soc_voltage_sensor_,    this->total_coulomb_sensor_,   this->real_coulomb_sensor_,
      this->total_power_in_sensor_, this->total_power_out_sensor_, this->work_status_sensor_,
      this->cell_count_sensor_,     this->power_sensor_,           this->cell_voltage_min_sensor_,
      this->cell_voltage_max_sensor_, this->cell_voltage_delta_sensor_});
}

}  // namespace pytes_e_box
}  // namespace esphome
