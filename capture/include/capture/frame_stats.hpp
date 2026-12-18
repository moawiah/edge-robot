#pragma once

#include <cstddef>
#include <vector>

namespace capture {

class FrameStats {
public:
    explicit FrameStats(double expected_interval_ms);

    void add_frame(double timestamp_ms);

    std::size_t interval_count() const;
    double mean_interval_ms() const;
    double fps() const;
    double jitter_ms() const;
    int dropped_frames() const;
    double max_interval_ms() const;

private:
    double expected_interval_ms_;
    bool has_previous_ = false;
    double previous_timestamp_ms_ = 0.0;
    std::vector<double> intervals_ms_;
};

}  // namespace capture