#include "yhs_can_control/command_safety.hpp"

#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
int failures = 0;

void expect(bool condition, const char * description)
{
  if (!condition) {
    std::cerr << "FAIL: " << description << '\n';
    ++failures;
  }
}

bool close(double actual, double expected, double tolerance = 1e-4)
{
  return std::abs(actual - expected) <= tolerance;
}
}  // namespace

int main()
{
  using yhs::command::Limits;
  using yhs_can_interfaces::msg::CtrlCmd;
  constexpr double pi = 3.14159265358979323846;
  const Limits limits{0.5, 1.0};
  CtrlCmd output;

  expect(yhs::command::convert_twist(0.2, 0.0, limits, output), "forward command accepted");
  expect(output.ctrl_cmd_gear == 3 && close(output.ctrl_cmd_linear, 0.2) &&
    close(output.ctrl_cmd_angular, 0.0), "forward maps to kinematic mode and metres per second");
  expect(yhs::command::convert_twist(-0.2, 0.0, limits, output), "reverse command accepted");
  expect(output.ctrl_cmd_gear == 3 && close(output.ctrl_cmd_linear, -0.2),
    "reverse retains signed velocity in kinematic mode");
  expect(yhs::command::convert_twist(0.0, pi / 4, limits, output), "rotation command accepted");
  expect(close(output.ctrl_cmd_linear, 0.0) && close(output.ctrl_cmd_angular, 45.0),
    "angular speed converts radians per second to degrees per second");
  expect(yhs::command::convert_twist(0.0, -pi / 4, limits, output), "negative rotation accepted");
  expect(close(output.ctrl_cmd_angular, -45.0), "negative rotation preserves sign");
  expect(yhs::command::convert_twist(8.0, -4.0, limits, output), "finite values beyond limits accepted");
  expect(close(output.ctrl_cmd_linear, 0.5) && close(output.ctrl_cmd_angular, -180.0 / pi),
    "linear and angular speeds are clamped independently");
  expect(yhs::command::convert_twist(-8.0, 4.0, limits, output), "opposite limits accepted");
  expect(close(output.ctrl_cmd_linear, -0.5) && close(output.ctrl_cmd_angular, 180.0 / pi),
    "clamps are symmetric");
  expect(yhs::command::convert_twist(0.0, 0.0, limits, output), "zero command accepted");
  expect(close(output.ctrl_cmd_linear, 0.0) && close(output.ctrl_cmd_angular, 0.0),
    "zero twist gives zero motion");

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  expect(!yhs::command::convert_twist(nan, 0.0, limits, output), "NaN linear rejected");
  expect(!yhs::command::convert_twist(0.0, nan, limits, output), "NaN angular rejected");
  expect(!yhs::command::convert_twist(inf, 0.0, limits, output), "infinite linear rejected");
  expect(!yhs::command::convert_twist(0.0, -inf, limits, output), "infinite angular rejected");

  CtrlCmd ctrl;
  ctrl.ctrl_cmd_gear = 3;
  ctrl.ctrl_cmd_linear = 32.767f;
  ctrl.ctrl_cmd_angular = 327.67f;
  expect(yhs::command::validate_ctrl(ctrl), "maximum positive encoded values accepted");
  ctrl.ctrl_cmd_linear = -32.768f;
  ctrl.ctrl_cmd_angular = -327.68f;
  expect(yhs::command::validate_ctrl(ctrl), "minimum negative encoded values accepted");
  ctrl.ctrl_cmd_linear = 32.769f;
  ctrl.ctrl_cmd_angular = 0.0f;
  expect(!yhs::command::validate_ctrl(ctrl), "unrepresentable linear rejected");
  ctrl.ctrl_cmd_linear = 0.0f;
  ctrl.ctrl_cmd_angular = -327.69f;
  expect(!yhs::command::validate_ctrl(ctrl), "unrepresentable angular rejected");
  ctrl.ctrl_cmd_linear = std::numeric_limits<float>::quiet_NaN();
  ctrl.ctrl_cmd_angular = 0.0f;
  expect(!yhs::command::validate_ctrl(ctrl), "nonfinite CtrlCmd rejected");

  using clock = std::chrono::steady_clock;
  const auto start = clock::time_point{};
  expect(!yhs::command::expired(start + std::chrono::milliseconds(99), start, 0.1),
    "command remains fresh before timeout");
  expect(yhs::command::expired(start + std::chrono::milliseconds(101), start, 0.1),
    "command expires after timeout");
  const CtrlCmd stopped = yhs::command::stopped();
  expect(stopped.ctrl_cmd_gear == 3 && close(stopped.ctrl_cmd_linear, 0.0) &&
    close(stopped.ctrl_cmd_angular, 0.0), "safe stop keeps kinematic mode with zero speeds");
  const CtrlCmd parked = yhs::command::parked();
  expect(parked.ctrl_cmd_gear == 1 && close(parked.ctrl_cmd_linear, 0.0) &&
    close(parked.ctrl_cmd_angular, 0.0), "safe command parks with zero speeds");

  if (failures) {
    std::cerr << failures << " checks failed\n";
    return 1;
  }
  std::cout << "All command safety checks passed\n";
  return 0;
}
