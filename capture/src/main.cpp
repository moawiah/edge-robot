#include <iostream>
#include <opencv2/videoio.hpp>
#include <chrono>
#include <opencv2/core.hpp>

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

    std::cout << "Width:  " << cap.get(cv::CAP_PROP_FRAME_WIDTH) << "\n"
              << "Height: " << cap.get(cv::CAP_PROP_FRAME_HEIGHT) << "\n"
              << "FPS:    " << cap.get(cv::CAP_PROP_FPS) << "\n";
              
              
    cv::Mat frame;
    auto previous = std::chrono::steady_clock::now();

    for (int i = 0; i < 100; ++i) {
        if (!cap.read(frame)) {
            std::cerr << "Failed to read frame " << i << "\n";
            return 1;
        }
        const auto now = std::chrono::steady_clock::now();
        const double interval_ms =
            std::chrono::duration<double, std::milli>(now - previous).count();
        previous = now;

        std::cout << "frame " << i << "  " << frame.cols << "x" << frame.rows
                  << "  interval " << interval_ms << " ms\n";
    }
    return 0;
}