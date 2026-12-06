"""M0 benchmark: YOLO TensorRT engine on the live AR0230 camera.

Runs inside the Ultralytics JetPack 6 container (command in RESULTS.md).
Reads MJPG 1280x720 @ 30 fps, runs the engine on every frame, writes an annotated
video and prints timing statistics and detection counts.
"""

import argparse
import statistics
import time

import cv2
from ultralytics import YOLO

WIDTH, HEIGHT, CAMERA_FPS = 1280, 720, 30


def percentile(values, q):
    """Return the q-quantile (0..1) of values, nearest-rank method."""
    ordered = sorted(values)
    return ordered[int(q * (len(ordered) - 1))]


def open_camera(index):
    """Open the camera in MJPG 1280x720 @ 30 fps (YUYV 720p is only 10 fps on the AR0230)."""
    cap = cv2.VideoCapture(index, cv2.CAP_V4L2)
    cap.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc(*"MJPG"))
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, WIDTH)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, HEIGHT)
    cap.set(cv2.CAP_PROP_FPS, CAMERA_FPS)
    if not cap.isOpened():
        raise SystemExit(f"Could not open camera {index}")
    return cap


def main():
    parser = argparse.ArgumentParser(description="YOLO TensorRT engine on the live camera")
    parser.add_argument("--engine", default="/work/models/yolo11n.engine")
    parser.add_argument("--camera", type=int, default=0, help="0 = /dev/video0")
    parser.add_argument("--seconds", type=float, default=60.0)
    parser.add_argument("--out", default="/work/runs/m0_live.mp4", help="annotated video")
    args = parser.parse_args()

    cap = open_camera(args.camera)
    model = YOLO(args.engine, task="detect")
    fourcc = cv2.VideoWriter_fourcc(*"mp4v")
    writer = cv2.VideoWriter(args.out, fourcc, CAMERA_FPS, (WIDTH, HEIGHT))

    ok, frame = cap.read()
    if not ok:
        raise SystemExit("Could not read from the camera")
    model(frame, verbose=False)  # warm-up: the first call allocates GPU buffers

    pre_ms, inf_ms, post_ms, frame_ms = [], [], [], []
    counts = {}
    start = last = time.time()
    while time.time() - start < args.seconds:
        ok, frame = cap.read()
        if not ok:
            print("camera read failed")
            break
        result = model(frame, verbose=False)[0]
        pre_ms.append(result.speed["preprocess"])
        inf_ms.append(result.speed["inference"])
        post_ms.append(result.speed["postprocess"])
        for cls in result.boxes.cls.tolist():
            name = result.names[int(cls)]
            counts[name] = counts.get(name, 0) + 1
        writer.write(result.plot())
        now = time.time()
        frame_ms.append((now - last) * 1000)
        last = now
    elapsed = time.time() - start
    cap.release()
    writer.release()

    fps = len(frame_ms) / elapsed
    print(f"frames: {len(frame_ms)} in {elapsed:.1f} s -> {fps:.1f} FPS end-to-end "
          f"(camera max {CAMERA_FPS})")
    print(f"inference ms      p50 {statistics.median(inf_ms):.1f}  "
          f"p99 {percentile(inf_ms, 0.99):.1f}")
    print(f"preprocess ms     p50 {statistics.median(pre_ms):.1f} | "
          f"postprocess ms p50 {statistics.median(post_ms):.1f}")
    print(f"frame-to-frame ms p50 {statistics.median(frame_ms):.1f}  "
          f"p99 {percentile(frame_ms, 0.99):.1f}")
    top = dict(sorted(counts.items(), key=lambda kv: -kv[1])[:8])
    print("detections (boxes summed over all frames):", top)


if __name__ == "__main__":
    main()
