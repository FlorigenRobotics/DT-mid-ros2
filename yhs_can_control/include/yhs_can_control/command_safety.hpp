#ifndef YHS_CAN_CONTROL_COMMAND_SAFETY_HPP
#define YHS_CAN_CONTROL_COMMAND_SAFETY_HPP

#include <algorithm>
#include <chrono>
#include <cmath>

#include "yhs_can_interfaces/msg/ctrl_cmd.hpp"

namespace yhs::command
{
constexpr double kDegreesPerRadian = 57.29577951308232;

struct Limits
{
  double linear;
  double angular_rad;
};

inline yhs_can_interfaces::msg::CtrlCmd parked()
{
  yhs_can_interfaces::msg::CtrlCmd cmd;
  cmd.ctrl_cmd_gear = 1;
  return cmd;
}

inline yhs_can_interfaces::msg::CtrlCmd stopped()
{
  yhs_can_interfaces::msg::CtrlCmd cmd;
  cmd.ctrl_cmd_gear = 3;
  return cmd;
}

inline bool validate_ctrl(const yhs_can_interfaces::msg::CtrlCmd & cmd)
{
  const double linear = static_cast<double>(cmd.ctrl_cmd_linear * 1000.0f);
  const double angular = static_cast<double>(cmd.ctrl_cmd_angular * 100.0f);
  return std::isfinite(linear) && std::isfinite(angular) &&
    std::trunc(linear) >= -32768.0 && std::trunc(linear) <= 32767.0 &&
    std::trunc(angular) >= -32768.0 && std::trunc(angular) <= 32767.0;
}

inline bool convert_twist(double linear, double angular_rad, const Limits & limits,
  yhs_can_interfaces::msg::CtrlCmd & cmd)
{
  if (!std::isfinite(linear) || !std::isfinite(angular_rad) ||
      !std::isfinite(limits.linear) || !std::isfinite(limits.angular_rad) ||
      limits.linear <= 0.0 || limits.angular_rad <= 0.0) {
    return false;
  }
  cmd = stopped();
  cmd.ctrl_cmd_linear = static_cast<float>(std::clamp(linear, -limits.linear, limits.linear));
  cmd.ctrl_cmd_angular = static_cast<float>(
    std::clamp(angular_rad, -limits.angular_rad, limits.angular_rad) * kDegreesPerRadian);
  return validate_ctrl(cmd);
}

inline bool expired(std::chrono::steady_clock::time_point now,
  std::chrono::steady_clock::time_point last, double timeout_seconds)
{
  return std::chrono::duration<double>(now - last).count() >= timeout_seconds;
}
}  // namespace yhs::command

#endif
