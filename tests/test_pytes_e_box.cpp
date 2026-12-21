// Host tests: parsers and polling state machine against a simulated console.
#include <algorithm>
#include <cstdio>
#include <map>

#include "pytes_e_box/pytes_e_box.h"
#include "pytes_e_box/sensor/pytes_e_box_battery_cell_sensor.h"
#include "pytes_e_box/sensor/pytes_e_box_battery_sensor.h"
#include "pytes_e_box/text_sensor/pytes_e_box_battery_cell_text_sensor.h"
#include "pytes_e_box/text_sensor/pytes_e_box_battery_text_sensor.h"

uint32_t fake_millis = 1000;

using namespace esphome;
using namespace esphome::pytes_e_box;

static int failures = 0;
#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      printf("  FAILED line %d: %s\n", __LINE__, #cond); \
      failures++; \
    } \
  } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static const char *const END = "Command completed successfully\r\n$$\r\n";

static std::string pwr_line(int bat, int volt, int curr, int soc, const char *base = "Dischg") {
  char buf[256];
  snprintf(buf, sizeof(buf),
           "%d     %d  %d  25000  24000  26000  3300   3310   %s   Normal   Normal   Normal   %d%%      "
           "26-12-05 10:11:12  Normal   Normal   SERIAL%d  E-BOX\r\n",
           bat, volt, curr, base, soc, bat);
  return buf;
}
static std::string pwr_reply(const std::string &lines) {
  return "pwr\r\n@\r\nPower Volt Curr Tempr\r\n" + lines + END;
}
static std::string pwr_n_reply(int bat, int soc_voltage) {
  return "pwr " + std::to_string(bat) + "\r\n@\r\n----------------\r\n Power " + std::to_string(bat) +
         "\r\n SOC Voltage     : " + std::to_string(soc_voltage) + "  mV\r\n" + END;
}
static std::string bat_reply(int bat, int cell0, int cell1) {
  return "bat " + std::to_string(bat) + "\r\n@\r\nBattery  Volt  Tempr  Base State\r\n0  " + std::to_string(cell0) +
         "  25000  Dischg  Normal  Normal  Normal  98%  -100\r\n1  " + std::to_string(cell1) +
         "  25000  Dischg  Normal  Normal  Normal  98%  -100\r\n" + END;
}

struct Rig {
  PytesEBoxComponent hub;
  PytesEBoxBatterySensor bat1{1}, bat2{2};
  PytesEBoxBatteryCellSensor cell1{1, 0}, cell2{2, 0};
  sensor::Sensor volt1, volt2, min1, min2, cv1, cv2, curr, power, soc, errors;
  binary_sensor::BinarySensor connected;
  std::map<std::string, std::string> replies;
  std::vector<std::string> sent;

  explicit Rig(BmsType type) {
    this->hub.set_driver_type(type);
    this->hub.set_system_battery_count(2);
    this->bat1.set_voltage_sensor(&this->volt1);
    this->bat2.set_voltage_sensor(&this->volt2);
    this->bat1.set_cell_voltage_min_sensor(&this->min1);
    this->bat2.set_cell_voltage_min_sensor(&this->min2);
    this->cell1.set_voltage_sensor(&this->cv1);
    this->cell2.set_voltage_sensor(&this->cv2);
    this->hub.set_total_current_sensor(&this->curr);
    this->hub.set_total_power_sensor(&this->power);
    this->hub.set_average_soc_sensor(&this->soc);
    this->hub.set_error_count_sensor(&this->errors);
    this->hub.set_connected_binary_sensor(&this->connected);
    for (BmsListener *l : std::initializer_list<BmsListener *>{&this->bat1, &this->bat2, &this->cell1, &this->cell2})
      this->hub.register_listener(l);
    this->hub.on_command = [this](const std::string &cmd) {
      this->sent.push_back(cmd);
      this->receive(this->replies[cmd]);
    };
    this->hub.setup();
  }
  void receive(const std::string &data) { this->hub.rx.insert(this->hub.rx.end(), data.begin(), data.end()); }
  void cycle(uint32_t ms = 60000) {
    this->sent.clear();
    this->hub.update();
    for (uint32_t t = 0; t < ms; t += 10) {
      fake_millis += 10;
      this->hub.loop();
    }
  }
  int count_sent(const char *cmd) { return (int) std::count(this->sent.begin(), this->sent.end(), cmd); }
  void answer_everything() {
    this->replies["pwr"] = pwr_reply(pwr_line(1, 50000, -2000, 80) + pwr_line(2, 51000, -1000, 60));
    this->replies["pwr 1"] = pwr_n_reply(1, 50100);
    this->replies["pwr 2"] = pwr_n_reply(2, 51100);
    this->replies["bat 1"] = bat_reply(1, 3301, 3305);
    this->replies["bat 2"] = bat_reply(2, 3402, 3406);
  }
};

static void test_normal_cycle() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.cycle();
  CHECK(rig.connected.state);
  CHECK(rig.sent.size() == 5);
  CHECK_NEAR(rig.errors.state, 0);
  CHECK_NEAR(rig.volt1.state, 50.0f);
  CHECK_NEAR(rig.volt2.state, 51.0f);
  CHECK_NEAR(rig.cv1.state, 3.301f);
  CHECK_NEAR(rig.cv2.state, 3.402f);
  CHECK_NEAR(rig.min2.state, 3.402f);
  CHECK_NEAR(rig.curr.state, -3.0f);
  CHECK_NEAR(rig.power.state, -151.0f);
  CHECK_NEAR(rig.soc.state, 70.0f);
}

static void test_one_battery_drops_out() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.cycle();
  rig.replies["pwr"] = pwr_reply(pwr_line(1, 50000, -2000, 80) + "2     -      -      -      Absent\r\n");
  rig.replies["pwr 2"] = std::string("pwr 2\r\n@\r\n") + END;
  rig.replies["bat 2"] = std::string("bat 2\r\n@\r\n") + END;
  rig.cycle();
  CHECK(rig.connected.state);
  CHECK_NEAR(rig.volt1.state, 50.0f);
  CHECK_NEAR(rig.cv1.state, 3.301f);
  CHECK(std::isnan(rig.volt2.state));
  CHECK(std::isnan(rig.cv2.state));
  CHECK(std::isnan(rig.min2.state));
  CHECK(std::isnan(rig.curr.state));
  CHECK(std::isnan(rig.power.state));
  CHECK(std::isnan(rig.soc.state));
  rig.answer_everything();
  rig.cycle();
  CHECK_NEAR(rig.volt2.state, 51.0f);
  CHECK_NEAR(rig.power.state, -151.0f);
}

static void test_no_answer_at_all() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.cycle();
  rig.replies.clear();
  rig.cycle(90000);
  CHECK(!rig.connected.state);
  CHECK(std::isnan(rig.volt1.state));
  CHECK(std::isnan(rig.power.state));
}

static void test_late_response_is_not_assigned_to_next_battery() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.hub.set_max_retries(0);
  rig.answer_everything();
  // "bat 1" is answered only after the hub gave up and moved on to "pwr 2".
  rig.replies["bat 1"] = "";
  rig.replies["pwr 2"] = bat_reply(1, 1111, 1112) + "PYTES>" + pwr_n_reply(2, 51100);
  sensor::Sensor soc_volt2;
  rig.bat2.set_soc_voltage_sensor(&soc_volt2);
  rig.replies["bat 2"] = "";
  rig.cycle(90000);
  CHECK(!rig.cv2.has_state());
  CHECK(!rig.cv1.has_state());
  // The real answer behind it is still used, without asking again.
  CHECK_NEAR(soc_volt2.state, 51.1f);
  CHECK(rig.count_sent("pwr 2") == 1);
}

static void test_leftover_terminator_is_skipped() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.replies["pwr"] = "$$\r\nPYTES>" + rig.replies["pwr"];
  rig.cycle();
  CHECK(rig.sent.size() == 5);
  CHECK_NEAR(rig.volt1.state, 50.0f);
}

static void test_eight_character_state() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.replies["pwr"] = pwr_reply(pwr_line(1, 46012, 1255, 4, "SysError") + pwr_line(2, 51000, -1000, 60));
  rig.cycle();
  CHECK_NEAR(rig.volt1.state, 46.012f);
}

static void test_lv1_cell_line() {
  // Console output from issue #11.
  Rig rig(BmsType::PYTES_LV1);
  sensor::Sensor current;
  rig.cell1.set_current_sensor(&current);
  rig.answer_everything();
  rig.replies["bat 1"] =
      std::string("bat 1\r\n@                \r\n"
                  "Battery  Volt     Curr     Tempr    Base State   Volt. State  Curr. State  Temp. State  Coulomb     \r\n"
                  "0        3349     -1990    31000    Dischg       Normal       Normal       Normal        98%      "
                  "98398 mAH\r\n") +
      END;
  rig.cycle();
  CHECK_NEAR(rig.cv1.state, 3.349f);
  CHECK_NEAR(current.state, -1.99f);
}

static void test_example_driver() {
  Rig rig(BmsType::EXAMPLE);
  rig.replies["stat 1"] = "EXAMPLE>stat 1\r\nV:53200 I:-1200 T:21000 SOC:87\r\n$$\r\n";
  rig.replies["stat 2"] = "EXAMPLE>stat 2\r\nV:53100 I:-800 T:21000 SOC:85\r\n$$\r\n";
  rig.cycle();
  CHECK(rig.connected.state);
  CHECK_NEAR(rig.volt1.state, 53.2f);
  CHECK_NEAR(rig.volt2.state, 53.1f);
  CHECK_NEAR(rig.curr.state, -2.0f);
  CHECK_NEAR(rig.soc.state, 86.0f);
}

static void test_pylontech() {
  const std::string old_fw =
      "Power Volt   Curr   Tempr  Tlow   Thigh  Vlow   Vhigh  Base.St  Volt.St  Curr.St  Temp.St  Coulomb  Time\r\r\n"
      "1     50548  8910   25000  24200  25000  3368   3371   Charge   Normal   Normal   Normal   97%      "
      "2021-06-30 20:49:45  Normal  Normal  22700    Normal\r\r\n";
  const std::string new_fw =
      "Power Volt Curr Tempr Tlow Tlow.Id Thigh Thigh.Id Vlow Vlow.Id Vhigh Vhigh.Id Base.St Volt.St\r\r\n"
      "1     49405 0   17600 13700 8      14500 0        3293 2       3294   0       Idle    Normal  Normal  Normal  "
      "60%     2025-12-05 00:53:41 Normal Normal 16600    Normal Normal\r\r\n"
      "2     49300 0   17600 13700 8      14500 0        3293 2       3294   0       Idle    Normal  Normal  Normal  "
      "58%     2025-12-05 00:53:41 Normal Normal 16600    Normal Normal\r\r\n";
  Rig rig(BmsType::PYLONTECH);
  rig.replies["pwr"] = new_fw;
  rig.cycle(30000);
  CHECK_NEAR(rig.volt1.state, 49.405f);
  CHECK_NEAR(rig.volt2.state, 49.3f);
  rig.replies["pwr"] = old_fw;  // battery 2 is gone
  rig.cycle(30000);
  CHECK_NEAR(rig.soc.state, 59.0f);  // totals of the cycle before
  rig.cycle(30000);
  CHECK_NEAR(rig.volt1.state, 50.548f);
  CHECK(std::isnan(rig.volt2.state));
  CHECK(std::isnan(rig.soc.state));
}

static void test_dead_link_is_detected_after_one_command() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.cycle();
  CHECK(rig.connected.state);
  rig.replies.clear();
  rig.cycle(12500);  // 3 attempts of 4 s
  CHECK(!rig.connected.state);
  CHECK(std::isnan(rig.volt1.state));
  CHECK(rig.sent.size() == 3);
  CHECK_NEAR(rig.errors.state, 3);
  // The next cycle starts normally once the console is back.
  rig.answer_everything();
  rig.cycle();
  CHECK(rig.connected.state);
  CHECK_NEAR(rig.volt1.state, 50.0f);
}

static void test_single_silent_command_does_not_abort() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.hub.set_max_retries(0);
  rig.answer_everything();
  rig.replies["pwr 1"] = "";
  rig.cycle();
  CHECK(rig.sent.size() == 5);
  CHECK(rig.connected.state);
  CHECK_NEAR(rig.cv2.state, 3.402f);
}

static void test_garbage_is_not_a_connection() {
  Rig rig(BmsType::PYTES_E_BOX);
  for (const char *cmd : {"pwr", "pwr 1", "pwr 2", "bat 1", "bat 2"})
    rig.replies[cmd] = std::string(cmd) + "\r\n@\r\nUnknown command\r\nsee help\r\nfor details\r\n" + END;
  rig.cycle();
  CHECK(!rig.connected.state);
  CHECK_NEAR(rig.errors.state, 2);  // pwr 1, pwr 2
}

static void test_parse_errors_are_counted() {
  Rig rig(BmsType::PYTES_E_BOX);
  rig.answer_everything();
  rig.replies["pwr"] = pwr_reply(pwr_line(1, 50000, -2000, 80) + "2     51000  garbage\r\n");
  rig.cycle();
  CHECK_NEAR(rig.errors.state, 1);

  Rig absent(BmsType::PYTES_E_BOX);
  absent.answer_everything();
  absent.replies["pwr"] = pwr_reply(pwr_line(1, 50000, -2000, 80) + "2     -      -      -      Absent\r\n");
  absent.replies["pwr 2"] = std::string("pwr 2\r\n@\r\n-----\r\nPower 2 Absent\r\n") + END;
  absent.replies["bat 2"] = std::string("bat 2\r\n@\r\n") + END;
  absent.cycle();
  CHECK_NEAR(absent.errors.state, 0);

  Rig pylon(BmsType::PYLONTECH);
  pylon.replies["pwr"] = "Power Volt Curr\r\r\n1 50548 8910 broken\r\r\n2 - - - - - - - Absent\r\r\n";
  pylon.cycle();
  CHECK_NEAR(pylon.errors.state, 1);
}

static void test_text_sensors_become_unknown() {
  Rig rig(BmsType::PYTES_E_BOX);
  PytesEBoxBatteryTextSensor text1(1), text2(2);
  PytesEBoxBatteryCellTextSensor cell_text2(2, 0);
  text_sensor::TextSensor base1, base2, fault2, cell_base2;
  text1.set_base_state_text_sensor(&base1);
  text2.set_base_state_text_sensor(&base2);
  text2.set_system_fault_text_sensor(&fault2);
  cell_text2.set_base_state_text_sensor(&cell_base2);
  rig.hub.register_listener(&text1);
  rig.hub.register_listener(&text2);
  rig.hub.register_listener(&cell_text2);
  rig.answer_everything();
  rig.replies["pwr 2"] = std::string("pwr 2\r\n@\r\n-----\r\n System Fault    : 0x0\r\n") + END;
  rig.cycle();
  CHECK(base1.state == "Dischg");
  CHECK(base2.state == "Dischg");
  CHECK(fault2.state == "0x0");
  CHECK(cell_base2.state == "Dischg");
  rig.replies["pwr"] = pwr_reply(pwr_line(1, 50000, -2000, 80));
  rig.replies["pwr 2"] = std::string("pwr 2\r\n@\r\n") + END;
  rig.replies["bat 2"] = std::string("bat 2\r\n@\r\n") + END;
  rig.cycle();
  CHECK(base1.state == "Dischg");
  CHECK(base2.state == "unknown");
  CHECK(fault2.state == "unknown");
  CHECK(cell_base2.state == "unknown");
}

static void test_details_parser() {
  Rig rig(BmsType::PYTES_E_BOX);
  PytesEBoxBatteryTextSensor text1(1);
  text_sensor::TextSensor barcode, protect;
  sensor::Sensor soc_volt, real, out, cells;
  text1.set_barcode_text_sensor(&barcode);
  text1.set_bat_protect_ena_text_sensor(&protect);
  rig.bat1.set_soc_voltage_sensor(&soc_volt);
  rig.bat1.set_real_coulomb_sensor(&real);
  rig.bat1.set_total_power_out_sensor(&out);
  rig.bat1.set_cell_count_sensor(&cells);
  rig.hub.register_listener(&text1);
  rig.answer_everything();
  rig.replies["pwr 1"] = std::string("pwr 1\r\n@\r\n-----\r\n"
                                     " SOC Voltage     : 50100  mV\r\n Real Coulomb    : 98398  mAH\r\n"
                                     " Total Power Out : 36000000000 AS\r\n Bat Num         : 16\r\n"
                                     " Barcode         : ABC123 X\r\n Bat Protect ENA : BOV BHV\r\n") +
                         END;
  rig.cycle();
  CHECK_NEAR(soc_volt.state, 50.1f);
  CHECK_NEAR(real.state, 98.398f);
  CHECK(std::fabs(out.state - 10000000.0f) < 2);
  CHECK_NEAR(cells.state, 16);
  CHECK(barcode.state == "ABC123 X");
  CHECK(protect.state == "BOV BHV");
}

int main() {
#define RUN(test) \
  printf("%s\n", #test); \
  test()
  RUN(test_normal_cycle);
  RUN(test_one_battery_drops_out);
  RUN(test_no_answer_at_all);
  RUN(test_late_response_is_not_assigned_to_next_battery);
  RUN(test_leftover_terminator_is_skipped);
  RUN(test_eight_character_state);
  RUN(test_lv1_cell_line);
  RUN(test_example_driver);
  RUN(test_pylontech);
  RUN(test_dead_link_is_detected_after_one_command);
  RUN(test_single_silent_command_does_not_abort);
  RUN(test_garbage_is_not_a_connection);
  RUN(test_parse_errors_are_counted);
  RUN(test_text_sensors_become_unknown);
  RUN(test_details_parser);
  printf(failures == 0 ? "OK\n" : "%d check(s) failed\n", failures);
  return failures == 0 ? 0 : 1;
}
