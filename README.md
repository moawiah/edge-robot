# edge-robot

[![CI](https://github.com/moawiah/edge-robot/actions/workflows/ci.yml/badge.svg)](https://github.com/moawiah/edge-robot/actions/workflows/ci.yml)

One robot car, one codebase: perception, tracking, deployment, ROS 2, state estimation and
robot learning on an NVIDIA Jetson Orin Nano Super, built in milestones M0–M8. Each milestone
adds one block to the same pipeline and ends with a tagged release, a benchmark table and a
short video.

## Hardware

| Item | Details |
| --- | --- |
| Compute | Jetson Orin Nano Super Developer Kit, 8 GB LPDDR5, 6× Cortex-A78AE, 1024-core Ampere GPU |
| Storage | 128 GB microSD (NVMe SSD planned for M4) |
| Camera | AR0230 USB 2.0 UVC, 1080p, MJPG 30 fps, rolling shutter, 95° HFOV, WDR |
| Training | Cloud GPUs (Kaggle); the Jetson only runs and measures models |

## Software (checked 2026-12-05)

| Component | Version |
| --- | --- |
| JetPack / L4T | 6.1 rev 1 / 36.4.2, Super mode (MAXN: CPU 1728 MHz, GPU 1020 MHz) |
| Ubuntu / kernel | 22.04.5 / 5.15.148-tegra |
| CUDA / cuDNN / TensorRT (host) | 12.6 / 9.3 / 10.3 |
| Docker | 27.4 with the NVIDIA container runtime |
| Ultralytics container | `ultralytics/ultralytics:latest-jetson-jetpack6` (Ultralytics 8.4.227, PyTorch 2.10, TensorRT 10.7) |

## Milestones

| | Milestone | Folder | Status |
| --- | --- | --- | --- |
| M0 | Reset the base: setup, YOLO in a container, CI | [`benchmarks/m0`](benchmarks/m0) | Done ([v0.0-m0](https://github.com/moawiah/edge-robot/releases/tag/v0.0-m0)) |
| M1 | Modern C++ capture pipeline | [`capture`](capture) | In progress |
| M2 | PyTorch training and a custom detector | [`perception`](perception) | Planned |
| M3 | Multi-object tracking with a Kalman filter | [`tracking`](tracking) | Planned |
| M4 | TensorRT in C++, INT8, profiling | [`perception`](perception), [`benchmarks`](benchmarks) | Planned |
| M5 | ROS 2 and the robot car | [`ros2_ws`](ros2_ws) | Planned |
| M6 | State estimation, mapping and control | [`estimation`](estimation), [`control`](control) | Planned |
| M7 | Imitation learning and sim-to-real | [`learning`](learning) | Planned |
| M8 | Research module and technical report | [`docs`](docs) | Planned |

## M0 result

YOLO11n, TensorRT FP16, 640 px input, MAXN, live camera at 1280×720 MJPG:

| Inference p50 / p99 | End-to-end | Power (VDD_IN) |
| --- | --- | --- |
| 11.0 / 11.1 ms | 19.1 FPS | ~6.0 W (3.3 W idle) |

The GPU is not the bottleneck: inference is 11 ms of a 51 ms frame; the rest is CPU work in
Python (decode, drawing, video encoding). Details and how to reproduce:
[`benchmarks/m0/RESULTS.md`](benchmarks/m0/RESULTS.md).

## Jetson setup

1. Power mode MAXN: `sudo nvpmodel -m 2` (check with `nvpmodel -q`).
2. Docker without sudo: `sudo usermod -aG docker $USER`, then log in again.
3. Tools: `sudo apt install v4l-utils python3-pip` and `sudo pip3 install -U jetson-stats`
   (if `jtop` says the service is missing: `sudo jtop --install-service`).
4. Container: `docker pull ultralytics/ultralytics:latest-jetson-jetpack6`.
5. Camera check: `v4l2-ctl -d /dev/video0 --list-formats-ext` (use MJPG; YUYV 720p is only 10 fps).
6. Back up the SD card before upgrades: [`scripts/make_sd_backup.sh`](scripts/make_sd_backup.sh).

## License

[MIT](LICENSE)
