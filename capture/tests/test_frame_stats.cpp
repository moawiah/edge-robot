#include "capture/frame_stats.hpp"

#include <gtest/gtest.h>

#include <cmath>

namespace {

constexpr double kPeriod = 1000.0 / 30.0;  // 33.333... ms at 30 fps

TEST(FrameStatsTest, EmptyHasNoIntervals) {
    capture::FrameStats stats(kPeriod);
    EXPECT_EQ(stats.interval_count(), 0u);
    EXPECT_DOUBLE_EQ(stats.mean_interval_ms(), 0.0);
    EXPECT_DOUBLE_EQ(stats.fps(), 0.0);
    EXPECT_DOUBLE_EQ(stats.jitter_ms(), 0.0);
    EXPECT_EQ(stats.dropped_frames(), 0);
    EXPECT_DOUBLE_EQ(stats.max_interval_ms(), 0.0);
}

TEST(FrameStatsTest, FirstFrameOnlySetsStart) {
    capture::FrameStats stats(kPeriod);
    stats.add_frame(1079.73);  // like frame 0 in Stage 2: start-up delay
    EXPECT_EQ(stats.interval_count(), 0u);
}

TEST(FrameStatsTest, PerfectThirtyFps) {
    capture::FrameStats stats(kPeriod);
    for (int i = 0; i <= 10; ++i) {
        stats.add_frame(i * kPeriod);
    }
    EXPECT_EQ(stats.interval_count(), 10u);
    EXPECT_NEAR(stats.mean_interval_ms(), kPeriod, 1e-9);
    EXPECT_NEAR(stats.fps(), 30.0, 1e-9);
    EXPECT_NEAR(stats.jitter_ms(), 0.0, 1e-9);
    EXPECT_EQ(stats.dropped_frames(), 0);
}

TEST(FrameStatsTest, KnownJitter) {
    // Intervals 30, 36, 30, 36 -> mean 33; deviations +-3;
    // sum of squares 36; divided by (4 - 1) = 12; jitter = sqrt(12) = 3.46
    capture::FrameStats stats(kPeriod);
    for (double t : {0.0, 30.0, 66.0, 96.0, 132.0}) {
        stats.add_frame(t);
    }
    EXPECT_EQ(stats.interval_count(), 4u);
    EXPECT_NEAR(stats.mean_interval_ms(), 33.0, 1e-9);
    EXPECT_NEAR(stats.jitter_ms(), std::sqrt(12.0), 1e-9);
    EXPECT_EQ(stats.dropped_frames(), 0);
}

TEST(FrameStatsTest, OneDroppedFrame) {
    // Frame 3 is missing: the gap from frame 2 to frame 4 is 2 periods
    capture::FrameStats stats(kPeriod);
    for (double t : {0.0, kPeriod, 2 * kPeriod, 4 * kPeriod}) {
        stats.add_frame(t);
    }
    EXPECT_EQ(stats.dropped_frames(), 1);
}

TEST(FrameStatsTest, TwoDroppedFrames) {
    // Frames 2 and 3 are missing: one gap of 3 periods
    capture::FrameStats stats(kPeriod);
    for (double t : {0.0, kPeriod, 4 * kPeriod}) {
        stats.add_frame(t);
    }
    EXPECT_EQ(stats.dropped_frames(), 2);
}

TEST(FrameStatsTest, MaxInterval) {
    // check highest interval
    capture::FrameStats stats(kPeriod);
    for (double t : {0.0, 30.0, 66.0, 96.0}) {
        stats.add_frame(t);
    }
    EXPECT_DOUBLE_EQ(stats.max_interval_ms(), 36.0);
}

}  // namespace