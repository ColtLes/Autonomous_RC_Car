#pragma once

#include <array>
#include <cstddef>

namespace navigation {

class TofNavigator {
public:
  static constexpr std::size_t SENSOR_COUNT = 7;

  using Distances = std::array<float, SENSOR_COUNT>;

  struct Output {
    float steering;
    float throttle;

    float target_angle_deg;
    float front_distance_m;
    float closest_distance_m;

    bool emergency_stop;
  };

  TofNavigator();

  Output update(const Distances &distances);

  void reset();

private:
  float calculateTargetAngle(const Distances &distances) const;

  float calculateSteering(float target_angle_deg);

  float calculateThrottle(const Distances &distances) const;

  float calculateFrontDistance(const Distances &distances) const;

  float calculateClosestDistance(const Distances &distances) const;

  float sanitizeDistance(float distance) const;

  // --------------------------------------------------------
  // Sensor Geometry
  // --------------------------------------------------------

  static constexpr std::array<float, SENSOR_COUNT> SENSOR_ANGLES_DEG = {
      -60.0F, -30.0F, -15.0F, 0.0F, 15.0F, 30.0F, 60.0F};

  // --------------------------------------------------------
  // Steering
  // --------------------------------------------------------

  static constexpr float MAX_STEERING_ANGLE_DEG = 60.0F;

  static constexpr float STEERING_FILTER_ALPHA = 0.20F;

  float filtered_steering_ = 0.0F;

  // --------------------------------------------------------
  // Distance Limits
  // --------------------------------------------------------

  static constexpr float MIN_VALID_DISTANCE_M = 0.05F;

  static constexpr float MAX_VALID_DISTANCE_M = 4.00F;

  // --------------------------------------------------------
  // Speed Control
  // --------------------------------------------------------

  static constexpr float EMERGENCY_STOP_DISTANCE_M = 0.20F;

  static constexpr float STOP_DISTANCE_M = 0.35F;

  static constexpr float SLOW_DISTANCE_M = 0.60F;

  static constexpr float MEDIUM_DISTANCE_M = 1.00F;

  static constexpr float SLOW_THROTTLE = 0.15F;

  static constexpr float MEDIUM_THROTTLE = 0.30F;

  static constexpr float FAST_THROTTLE = 0.50F;
};

} // namespace navigation