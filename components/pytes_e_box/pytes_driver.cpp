#include "pytes_driver.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace esphome {
namespace pytes_e_box {

static const char *const TAG = "pytes_e_box";

static const uint8_t STR_MIN_LEN = 16;
static const uint8_t STR_MAX_LEN = 60;

// Same result as std::regex_replace(line, "(^\s|\s{2,})", ""): drop one leading
// whitespace char and every run of two or more whitespace chars.
static void collapse_whitespace(std::string &line) {
  std::string out;
  out.reserve(line.size());
  const size_t n = line.size();
  size_t i = (n > 0 && isspace((unsigned char) line[0])) ? 1 : 0;
  while (i < n) {
    if (!isspace((unsigned char) line[i])) {
      out += line[i++];
      continue;
    }
    size_t j = i;
    while (j < n && isspace((unsigned char) line[j])) {
      j++;
    }
    if (j - i == 1) {
      out += line[i];
    }
    i = j;
  }
  line.swap(out);
}

void PytesDriver::add_command_(std::vector<PollingCommand> &queue, const char *command, int index, BmsCommandId id) {
  PollingCommand cmd;
  cmd.command = command;
  cmd.errors = 0;
  cmd.index = index;
  cmd.identifier = id;
  cmd.length = strlen(command);
  queue.push_back(cmd);
}

void PytesDriver::build_commands(std::vector<PollingCommand> &queue, int battery_count) {
  this->add_command_(queue, "pwr", 0, PYTES_PWR);
  std::string cmd;
  for (int i = 1; i <= battery_count; i++) {
    cmd = "pwr " + to_string(i);
    this->add_command_(queue, cmd.c_str(), i, PYTES_PWR_INDEX);
    cmd = "bat " + to_string(i);
    this->add_command_(queue, cmd.c_str(), i, PYTES_BAT_INDEX);
  }
}

BmsCommandId PytesDriver::read_command(const std::string &line, int &index) {
  char cmd_[8] = {0};
  int no_ = -1;
  const int parsed = sscanf(line.c_str(), "PYTES>%7s %d", cmd_, &no_);
  if (parsed <= 0) {
    if (sscanf(line.c_str(), "%7s %d", cmd_, &no_) <= 0) {
      ESP_LOGE(TAG, "Line dont have 'Pytes>' tag: %s", line.c_str());
      return CMD_ERROR;
    }
  }
  index = no_ >= 1 ? no_ : 0;
  std::string command = cmd_;
  if ((command == "pwr") && (no_ == -1)) {
    return PYTES_PWR;
  }
  if ((command == "pwr") && (no_ >= 1)) {
    return PYTES_PWR_INDEX;
  }
  if ((command == "bat") && (no_ == -1)) {
    return PYTES_BAT;
  }
  if ((command == "bat") && (no_ >= 1)) {
    return PYTES_BAT_INDEX;
  }
  return CMD_NIL;
}

int PytesDriver::is_line_complete(const std::string &line) {
  if (line == "$$") {
    return 1;
  }
  if (line.rfind("Command completed successfully", 0) == 0) {
    return 2;
  }
  return 0;
}

bool PytesDriver::needs_line_preprocess(BmsCommandId cmd) { return cmd == PYTES_PWR_INDEX; }

void PytesDriver::preprocess_line(BmsCommandId cmd, std::string &line) {
  collapse_whitespace(line);
}

std::string PytesDriver::command_to_string(BmsCommandId cmd) {
  switch (cmd) {
    case CMD_NIL:
      return "Not in List";
    case PYTES_PWR:
      return "Power Data";
    case PYTES_PWR_INDEX:
      return "Power Data Index";
    case PYTES_BAT_INDEX:
      return "Battery Data Index";
    case PYTES_BAT:
      return "Battery Data";
    case CMD_ERROR:
      return "ERROR?!";
    default:
      return "No Command found!";
  }
}

void PytesDriver::reset() {
  this->bat_ = {};
  this->cell_ = {};
  this->details_found_ = false;
  this->details_absent_ = false;
}

BmsEmit PytesDriver::parse_line(BmsCommandId cmd, const std::string &line, int index) {
  switch (cmd) {
    case PYTES_PWR:
      return this->parse_pwr_line_(line);
    case PYTES_PWR_INDEX:
      this->parse_pwr_index_(line, index);
      return BmsEmit::NONE;
    case PYTES_BAT_INDEX:
      return this->parse_bat_index_(line, index);
    default:
      return BmsEmit::NONE;
  }
}

BmsEmit PytesDriver::command_complete(BmsCommandId cmd, int index) {
  if (cmd == PYTES_PWR_INDEX) {
    if (!this->details_found_) {
      if (this->details_absent_) {
        return BmsEmit::NONE;
      }
      ESP_LOGE(TAG, "no known field in the response to 'pwr %d'", index);
      return BmsEmit::INVALID;
    }
    this->bat_.bat_num = index;
    return BmsEmit::BATTERY;
  }
  if (cmd == PYTES_BAT_INDEX) {
    return BmsEmit::CELL_BATCH_END;
  }
  return BmsEmit::NONE;
}

BmsEmit PytesDriver::parse_pwr_line_(const std::string &line) {
  if (line.empty() || !isdigit((unsigned char) line[0]) || (line.find("Absent") != std::string::npos)) {
    return BmsEmit::NONE;
  }

  int bat_num = 0, voltage, current, temperature, tlow, thigh, vlow, vhigh, coulomb;
  int date_a, date_b, date_c, hour, minute, sec;
  char base_st[STR_MIN_LEN], volt_st[STR_MIN_LEN], curr_st[STR_MIN_LEN], temp_st[STR_MIN_LEN];
  char bv_st[STR_MIN_LEN], bt_st[STR_MIN_LEN], serial_st[STR_MAX_LEN], devtype_st[STR_MAX_LEN];

  const int parsed = sscanf(                                                                       // NOLINT
      line.c_str(), "%d %d %d %d %d %d %d %d %15s %15s %15s %15s %d%% %d-%d-%d %d:%d:%d %15s %15s %59s %59s",  // NOLINT
      &bat_num, &voltage, &current, &temperature, &tlow, &thigh, &vlow, &vhigh,                    // NOLINT
      base_st, volt_st, curr_st, temp_st, &coulomb, &date_a, &date_b, &date_c, &hour,             // NOLINT
      &minute, &sec, bv_st, bt_st, serial_st, devtype_st);                                         // NOLINT

  if (parsed != 23) {
    ESP_LOGE(TAG, "invalid pwr line: found %d of 23 items (battery %d): %s", parsed, bat_num, line.c_str());
    return BmsEmit::INVALID;
  }
  if (bat_num <= 0) {
    ESP_LOGE(TAG, "invalid bat_num in line %s", line.c_str());
    return BmsEmit::INVALID;
  }

  this->bat_ = {};
  this->bat_.bat_num = bat_num;
  this->bat_.voltage = (float) voltage;
  this->bat_.current = (float) current;
  this->bat_.temperature = (float) temperature;
  this->bat_.temperature_low = (float) tlow;
  this->bat_.temperature_high = (float) thigh;
  this->bat_.voltage_low = (float) vlow;
  this->bat_.voltage_high = (float) vhigh;
  this->bat_.coulomb = (float) coulomb;
  this->bat_.base_state = base_st;
  this->bat_.voltage_state = volt_st;
  this->bat_.current_state = curr_st;
  this->bat_.temperature_state = temp_st;
  this->bat_.balance_voltage_state = bv_st;
  this->bat_.balance_temperature_state = bt_st;
  char time_buf[24];
  // Keep the date in the order the BMS prints it.
  snprintf(time_buf, sizeof(time_buf), "%02d-%02d-%02d %02d:%02d:%02d", date_a, date_b, date_c, hour, minute, sec);
  this->bat_.device_time = time_buf;
  return BmsEmit::BATTERY;
}

BmsEmit PytesDriver::parse_bat_index_(const std::string &line, int index) {
  if (line.empty() || !isdigit((unsigned char) line[0])) {
    return BmsEmit::NONE;
  }

  int cell_num = 0, cell_volt, cell_tempr, cell_coulomb, cell_curr;
  char base_st[STR_MIN_LEN], volt_st[STR_MIN_LEN], curr_st[STR_MIN_LEN], temp_st[STR_MIN_LEN];

  const int parsed = sscanf(                                            // NOLINT
      line.c_str(), "%d %d %d %15s %15s %15s %15s %d%% %d",                 // NOLINT
      &cell_num, &cell_volt, &cell_tempr, base_st, volt_st,            // NOLINT
      curr_st, temp_st, &cell_coulomb, &cell_curr);                     // NOLINT

  if (parsed != 9) {
    ESP_LOGE(TAG, "invalid cell line: found %d of 9 items (cell %d): %s", parsed, cell_num, line.c_str());
    return BmsEmit::INVALID;
  }

  this->cell_ = {};
  this->cell_.bat_num = index;
  this->cell_.cell_num = cell_num;
  this->cell_.voltage = (float) cell_volt;
  this->cell_.temperature = (float) cell_tempr;
  this->cell_.coulomb = (float) cell_coulomb;
  this->cell_.current = (float) cell_curr;
  this->cell_.base_state = base_st;
  this->cell_.voltage_state = volt_st;
  this->cell_.current_state = curr_st;
  this->cell_.temperature_state = temp_st;
  return BmsEmit::CELL;
}

void PytesDriver::parse_pwr_index_(const std::string &line, int index) {
  this->bat_.bat_num = index;
  if (line.find("Absent") != std::string::npos || line.find("absent") != std::string::npos) {
    this->details_absent_ = true;
  }

  // The prefixes are written the way collapse_whitespace() leaves them.
  auto number = [&](const char *prefix, float &target) {
    long long v;
    if (line.rfind(prefix, 0) == 0 && sscanf(line.c_str() + strlen(prefix), "%lld", &v) == 1) {
      target = (float) v;
      this->details_found_ = true;
    }
  };
  auto text = [&](const char *prefix, std::string &target) {
    char buf[STR_MAX_LEN];
    if (line.rfind(prefix, 0) == 0 && sscanf(line.c_str() + strlen(prefix), " %59[^\n\r]", buf) == 1) {
      target = buf;
      this->details_found_ = true;
    }
  };

  number("SOC Voltage:", this->bat_.soc_voltage);
  number("Total Coulomb:", this->bat_.total_coulomb);
  number("Real Coulomb:", this->bat_.real_coulomb);
  number("Total Power In:", this->bat_.total_power_in);
  number("Work Status:", this->bat_.work_status);
  number("Bat Num:", this->bat_.cell_count);
  number("Total Power Out :", this->bat_.total_power_out);

  text("Barcode:", this->bat_.barcode);
  text("Firm Version:", this->bat_.firm_version);
  text("Coul. Status:", this->bat_.coulomb_status);
  text("Bat Status:", this->bat_.bat_status);
  text("CMOS Status:", this->bat_.cmos_status);
  text("DMOS Status:", this->bat_.dmos_status);
  text("Bat Protect ENA :", this->bat_.bat_protect_ena);
  text("Pwr Protect ENA :", this->bat_.pwr_protect_ena);
  text("Bat Events:", this->bat_.bat_events);
  text("Power Events:", this->bat_.power_events);
  text("System Fault:", this->bat_.system_fault);
  text("DevType:", this->bat_.dev_type);
}

}  // namespace pytes_e_box
}  // namespace esphome
