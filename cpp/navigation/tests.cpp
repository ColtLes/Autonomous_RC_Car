#include "navigation/navigation.hpp"

#include <gtest/gtest.h>

#include <cmath>

namespace {

constexpr float FLOAT_TOLERANCE = 0.001F;

} // namespace

// ============================================================
// Straight Line
// ============================================================

TEST(TofNavigatorTests, StraightLineProducesZeroSteering) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {2.0F, 2.0F, 2.0F, 2.0F,
                                                   2.0F, 2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_NEAR(output.target_angle_deg, 0.0F, FLOAT_TOLERANCE);

  EXPECT_NEAR(output.steering, 0.0F, FLOAT_TOLERANCE);

  EXPECT_FLOAT_EQ(output.throttle, 0.50F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Turn Right
// ============================================================

TEST(TofNavigatorTests, OpenSpaceOnRightProducesRightTurn) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {
      0.50F, // -60
      0.60F, // -30
      0.80F, // -15
      0.90F, //   0
      1.20F, // +15
      1.80F, // +30
      2.20F  // +60
  };

  const auto output = navigator.update(distances);

  EXPECT_GT(output.target_angle_deg, 0.0F);

  EXPECT_GT(output.steering, 0.0F);

  // Exact expected weighted angle is ~32.28 degrees.
  EXPECT_NEAR(output.target_angle_deg, 32.2798F, 0.01F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Turn Left
// ============================================================

TEST(TofNavigatorTests, OpenSpaceOnLeftProducesLeftTurn) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {
      2.20F, // -60
      1.80F, // -30
      1.20F, // -15
      0.90F, //   0
      0.80F, // +15
      0.60F, // +30
      0.50F  // +60
  };

  const auto output = navigator.update(distances);

  EXPECT_LT(output.target_angle_deg, 0.0F);

  EXPECT_LT(output.steering, 0.0F);

  EXPECT_NEAR(output.target_angle_deg, -32.2798F, 0.01F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Emergency Stop
// ============================================================

TEST(TofNavigatorTests, ObstacleTooCloseTriggersEmergencyStop) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {
      2.0F,  2.0F, 1.0F,
      0.15F, // obstacle directly ahead
      1.0F,  2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_TRUE(output.emergency_stop);

  EXPECT_FLOAT_EQ(output.throttle, 0.0F);

  EXPECT_NEAR(output.closest_distance_m, 0.15F, FLOAT_TOLERANCE);

  EXPECT_NEAR(output.front_distance_m, 0.15F, FLOAT_TOLERANCE);
}

// ============================================================
// Turn Coming Up - Right
// ============================================================

TEST(TofNavigatorTests, UpcomingRightTurnBiasesCarRight) {
  navigation::TofNavigator navigator;

  /*
   * The road ahead starts closing,
   * while the right side becomes increasingly open.
   */
  navigation::TofNavigator::Distances distances = {
      0.80F, // -60
      0.90F, // -30
      0.70F, // -15
      0.55F, //   0
      1.00F, // +15
      1.80F, // +30
      2.50F  // +60
  };

  const auto output = navigator.update(distances);

  EXPECT_GT(output.target_angle_deg, 20.0F);

  EXPECT_GT(output.steering, 0.0F);

  EXPECT_NEAR(output.target_angle_deg, 32.7626F, 0.01F);

  // Front sensor is only 0.55 m away,
  // so car should slow down.
  EXPECT_FLOAT_EQ(output.throttle, 0.15F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Turn Coming Up - Left
// ============================================================

TEST(TofNavigatorTests, UpcomingLeftTurnBiasesCarLeft) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {
      2.50F, // -60
      1.80F, // -30
      1.00F, // -15
      0.55F, //   0
      0.70F, // +15
      0.90F, // +30
      0.80F  // +60
  };

  const auto output = navigator.update(distances);

  EXPECT_LT(output.target_angle_deg, -20.0F);

  EXPECT_LT(output.steering, 0.0F);

  EXPECT_NEAR(output.target_angle_deg, -32.7626F, 0.01F);

  EXPECT_FLOAT_EQ(output.throttle, 0.15F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Weighting Test
// ============================================================

TEST(TofNavigatorTests,
     FartherSensorsHaveMoreInfluenceBecauseWeightsAreSquared) {
  navigation::TofNavigator navigator;

  /*
   * Right side is significantly farther away.
   *
   * Because weight = distance^2:
   *
   * 1.0 m -> weight 1
   * 2.0 m -> weight 4
   *
   * Therefore the 2 m sensor should have
   * substantially more influence.
   */
  navigation::TofNavigator::Distances distances = {1.0F, 1.0F, 1.0F, 1.0F,
                                                   1.0F, 1.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_GT(output.target_angle_deg, 0.0F);

  EXPECT_GT(output.steering, 0.0F);

  /*
   * Expected:
   *
   * Left/right symmetric 1 m readings cancel.
   *
   * +60 sensor:
   *     distance = 2
   *     weight = 4
   *
   * The other +60-equivalent symmetric contribution
   * would only have weight 1.
   */
  EXPECT_GT(output.target_angle_deg, 15.0F);
}

// ============================================================
// Slow Down
// ============================================================

TEST(TofNavigatorTests, ModerateObstacleCausesSlowThrottle) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {2.0F,  2.0F, 0.55F, 0.55F,
                                                   0.55F, 2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_FLOAT_EQ(output.throttle, 0.15F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Medium Speed
// ============================================================

TEST(TofNavigatorTests, MediumClearanceProducesMediumThrottle) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {2.0F,  2.0F, 0.80F, 0.80F,
                                                   0.80F, 2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_FLOAT_EQ(output.throttle, 0.30F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Full Speed
// ============================================================

TEST(TofNavigatorTests, ClearPathProducesFastThrottle) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {2.0F, 2.0F, 2.0F, 2.0F,
                                                   2.0F, 2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_FLOAT_EQ(output.throttle, 0.50F);

  EXPECT_FALSE(output.emergency_stop);
}

// ============================================================
// Side Emergency
// ============================================================

TEST(TofNavigatorTests, VeryCloseSideObstacleAlsoTriggersEmergencyStop) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {
      0.10F, // far-left sensor extremely close
      2.0F,  2.0F, 2.0F, 2.0F, 2.0F, 2.0F};

  const auto output = navigator.update(distances);

  EXPECT_TRUE(output.emergency_stop);

  EXPECT_FLOAT_EQ(output.throttle, 0.0F);
}

// ============================================================
// Steering Filter
// ============================================================

TEST(TofNavigatorTests, SteeringIsSmoothedOverMultipleUpdates) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances distances = {0.5F, 0.5F, 0.5F, 0.5F,
                                                   1.5F, 2.0F, 2.5F};

  const auto first = navigator.update(distances);

  const auto second = navigator.update(distances);

  const auto third = navigator.update(distances);

  /*
   * The target direction stays the same,
   * but filtered steering should move toward it
   * gradually instead of jumping instantly.
   */
  EXPECT_GT(first.steering, 0.0F);

  EXPECT_GT(second.steering, first.steering);

  EXPECT_GT(third.steering, second.steering);

  EXPECT_LE(third.steering, 1.0F);
}

// ============================================================
// Reset
// ============================================================

TEST(TofNavigatorTests, ResetClearsSteeringFilter) {
  navigation::TofNavigator navigator;

  navigation::TofNavigator::Distances right_turn = {0.5F, 0.5F, 0.5F, 0.5F,
                                                    1.5F, 2.0F, 2.5F};

  navigator.update(right_turn);

  navigator.update(right_turn);

  navigator.reset();

  navigation::TofNavigator::Distances straight = {2.0F, 2.0F, 2.0F, 2.0F,
                                                  2.0F, 2.0F, 2.0F};

  const auto output = navigator.update(straight);

  EXPECT_NEAR(output.steering, 0.0F, FLOAT_TOLERANCE);
}