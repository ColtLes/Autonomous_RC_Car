#include "navigation/navigation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace navigation {

TofNavigator::TofNavigator() = default;

void TofNavigator::reset() { filtered_steering_ = 0.0F; }

TofNavigator::Output TofNavigator::update(const Distances &distances) {
  Output output{};

  output.closest_distance_m = calculateClosestDistance(distances);

  output.front_distance_m = calculateFrontDistance(distances);

  output.target_angle_deg = calculateTargetAngle(distances);

  output.emergency_stop =
      output.closest_distance_m <= EMERGENCY_STOP_DISTANCE_M;

  // --------------------------------------------------------
  // Steering
  // --------------------------------------------------------

  output.steering = -1 * calculateSteering(output.target_angle_deg);

  // --------------------------------------------------------
  // Throttle
  // --------------------------------------------------------

  if (output.emergency_stop) {
    output.throttle = 0.0F;
  } else {
    output.throttle = calculateThrottle(distances);
  }

  return output;
}

// ============================================================
// Target Direction
// ============================================================

float TofNavigator::calculateTargetAngle(const Distances &distances) const {
  float weighted_angle = 0.0F;

  float total_weight = 0.0F;

  for (std::size_t i = 0; i < SENSOR_COUNT; ++i) {
    const float distance = sanitizeDistance(distances[i]);

    /*
     * Squaring the distance gives more influence
     * to directions with significantly more free space.
     *
     * Example:
     *
     * 0.5 m -> weight 0.25
     * 1.0 m -> weight 1.00
     * 2.0 m -> weight 4.00
     */
    const float weight = distance * distance;

    weighted_angle += SENSOR_ANGLES_DEG[i] * weight;

    total_weight += weight;
  }

  if (total_weight <= std::numeric_limits<float>::epsilon()) {
    return 0.0F;
  }

  return weighted_angle / total_weight;
}

// ============================================================
// Steering
// ============================================================

float TofNavigator::calculateSteering(float target_angle_deg) {
  float raw_steering = target_angle_deg / MAX_STEERING_ANGLE_DEG;

  raw_steering = std::clamp(raw_steering, -1.0F, 1.0F);

  /*
   * Low-pass filter:
   *
   * new =
   *     old * 0.8 +
   *     requested * 0.2
   *
   * This prevents the steering servo from rapidly
   * twitching because of noisy ToF measurements.
   */
  filtered_steering_ = ((1.0F - STEERING_FILTER_ALPHA) * filtered_steering_) +

                       (STEERING_FILTER_ALPHA * raw_steering);

  return std::clamp(filtered_steering_, -1.0F, 1.0F);
}

// ============================================================
// Throttle
// ============================================================

float TofNavigator::calculateThrottle(const Distances &distances) const {
  const float front_distance = calculateFrontDistance(distances);

  if (front_distance < STOP_DISTANCE_M) {
    return 0.0F;
  }

  if (front_distance < SLOW_DISTANCE_M) {
    return SLOW_THROTTLE;
  }

  if (front_distance < MEDIUM_DISTANCE_M) {
    return MEDIUM_THROTTLE;
  }

  return FAST_THROTTLE;
}

// ============================================================
// Front Distance
// ============================================================

float TofNavigator::calculateFrontDistance(const Distances &distances) const {
  /*
   * Center three sensors:
   *
   * index 2 = -15 degrees
   * index 3 =   0 degrees
   * index 4 = +15 degrees
   */

  const float left = sanitizeDistance(distances[2]);

  const float center = sanitizeDistance(distances[3]);

  const float right = sanitizeDistance(distances[4]);

  return std::min({left, center, right});
}

// ============================================================
// Closest Obstacle
// ============================================================

float TofNavigator::calculateClosestDistance(const Distances &distances) const {
  float closest = MAX_VALID_DISTANCE_M;

  for (const float distance : distances) {
    closest = std::min(closest, sanitizeDistance(distance));
  }

  return closest;
}

// ============================================================
// Distance Validation
// ============================================================

float TofNavigator::sanitizeDistance(float distance) const {
  /*
   * Invalid or non-finite reading:
   * treat it as maximum range instead of allowing
   * bad data into the steering calculation.
   */

  if (!std::isfinite(distance)) {
    return MAX_VALID_DISTANCE_M;
  }

  if (distance < MIN_VALID_DISTANCE_M) {
    return MIN_VALID_DISTANCE_M;
  }

  if (distance > MAX_VALID_DISTANCE_M) {
    return MAX_VALID_DISTANCE_M;
  }

  return distance;
}

} // namespace navigation