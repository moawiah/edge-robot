#include "capture/frame_stats.hpp"

#include <chrono>
#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

int main() {
    cv::VideoCapture cap(0, cv::CAP_V4L2);
    if (!cap.isOpened()) {
        std::cerr << "Could not open /dev/video0\n";
        return 1;
    }

    cap.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    cap.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
    cap.set(cv::CAP_PROP_FPS, 30);

    const int frame_count = 300;  // 10 seconds at 30 fps
    capture::FrameStats stats(1000.0 / 30.0);
    cv::Mat frame;
    const auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < frame_count; ++i) {
        if (!cap.read(frame)) {
            std::cerr << "Failed to read frame " << i << "\n";
            return 1;
        }
        const auto now = std::chrono::steady_clock::now();
        stats.add_frame(std::chrono::duration<double, std::milli>(now - start).count());
    }

    std::cout << "Frames:        " << frame_count << "\n"
              << "Intervals:     " << stats.interval_count() << "\n"
              << "Mean interval: " << stats.mean_interval_ms() << " ms\n"
              << "FPS:           " << stats.fps() << "\n"
              << "Jitter:        " << stats.jitter_ms() << " ms\n"
              << "Dropped:       " << stats.dropped_frames() << "\n"
              << "Max Interval:  " << stats.max_interval_ms() << "\n";
    return 0;
}