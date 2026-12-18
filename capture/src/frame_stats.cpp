#include "capture/frame_stats.hpp"

#include <cmath>

namespace capture {

FrameStats::FrameStats(double expected_interval_ms)
    : expected_interval_ms_(expected_interval_ms) {}

void FrameStats::add_frame(double timestamp_ms) {
    if (has_previous_) {
        intervals_ms_.push_back(timestamp_ms - previous_timestamp_ms_);
    }
    previous_timestamp_ms_ = timestamp_ms;
    has_previous_ = true;
}

std::size_t FrameStats::interval_count() const {
    return intervals_ms_.size();
}

double FrameStats::mean_interval_ms() const {
    if (intervals_ms_.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (double interval : intervals_ms_) {
        sum += interval;
    }
    return sum / static_cast<double>(intervals_ms_.size());
}

double FrameStats::max_interval_ms() const {
    if (intervals_ms_.empty()) {
        return 0.0;
    }
    double max = 0.0;
    for (double interval : intervals_ms_) {
        if (interval > max){
            max = interval;
        }
    }
    return max;
}

double FrameStats::fps() const {
    const double mean = mean_interval_ms();
    if (mean <= 0.0) {
        return 0.0;
    }
    return 1000.0 / mean;
}

double FrameStats::jitter_ms() const {
    if (intervals_ms_.size() < 2) {
        return 0.0;
    }
    const double mean = mean_interval_ms();
    double sum_sq = 0.0;
    for (double interval : intervals_ms_) {
        const double d = interval - mean;
        sum_sq += d * d;
    }
    return std::sqrt(sum_sq / static_cast<double>(intervals_ms_.size() - 1));
}

int FrameStats::dropped_frames() const {
    int dropped = 0;
    for (double interval : intervals_ms_) {
        const long periods = std::lround(interval / expected_interval_ms_);
        if (periods > 1) {
            dropped += static_cast<int>(periods - 1);
        }
    }
    return dropped;
}

}  // namespace capture