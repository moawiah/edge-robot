# M0 results: YOLO11n TensorRT FP16 on the live camera

Run on 2026-12-05. YOLO11n (COCO, 80 classes) as a TensorRT FP16 engine, 640×640 input,
in the Ultralytics JetPack 6 container, power mode MAXN (Super clocks), `jetson_clocks` off.
Camera: AR0230, MJPG 1280×720 @ 30 fps. Each run is 60 s.

## Results

| Run | Scene | Frames | End-to-end FPS | Inference p50 / p99 (ms) | Pre / post p50 (ms) | Frame-to-frame p50 / p99 (ms) | Power VDD_IN avg |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | Blank wall (no objects) | 1312 | 21.9 | 11.0 / 11.5 | 3.7 / 1.4 | 45.1 / 49.9 | 6.0 W |
| 2 | Desk and room | 1145 | 19.1 | 11.0 / 11.1 | 3.7 / 3.2 | 51.4 / 55.5 | not logged |

Idle power: 3.3 W. During run 1: GPU load 46 % average, CPU 14 % average, junction temperature
48 °C. Raw log: [`tegrastats_maxn.log`](tegrastats_maxn.log) (one line every 500 ms).

## Where the time goes (run 2)

| Stage | ms per frame | Runs on |
| --- | --- | --- |
| Inference (TensorRT engine) | 11.0 | GPU |
| Pre-processing (resize to 640, normalise, copy to GPU) | 3.7 | CPU |
| Post-processing (confidence filter, NMS) | 3.2 | CPU |
| Camera read and MJPG decode, drawing boxes, MP4 encoding (not measured separately) | ~33.5 | CPU |
| **Total** | **51.4** | |

The model alone could run at about 90 FPS (1000 / 11 ms). End-to-end is limited by CPU work in
Python, not by the GPU or the camera. More objects in view raise post-processing and drawing time,
which is why run 2 is slower than run 1 although inference is unchanged.
To address in M1 (C++ capture thread) and M4 (GPU pre-processing, hardware JPEG decode).

## Observations from the video

- Boxes flicker on and off between frames: there is no tracking yet (M3).
- "person" is detected on the hand only, not on the body: a limit of the pretrained COCO model
  for this camera view (data and fine-tuning in M2).
- The monitor is labelled "tv": COCO has no monitor class.

## Reproduce

On the Jetson, from a folder `~/edge-robot` with `models/`, `runs/` and this script:

```bash
# 1. Export: yolo11n.pt (downloaded automatically) -> yolo11n.onnx -> yolo11n.engine (about 8 min)
docker run --rm --runtime nvidia --ipc=host -v ~/edge-robot:/work -w /work/models \
  ultralytics/ultralytics:latest-jetson-jetpack6 \
  yolo export model=yolo11n.pt format=engine half=True imgsz=640 device=0

# 2. Power log in the background
tegrastats --interval 500 --logfile ~/edge-robot/logs/m0_tegrastats_maxn.log &

# 3. Live run (60 s)
docker run -it --rm --runtime nvidia --ipc=host --device /dev/video0 -v ~/edge-robot:/work \
  ultralytics/ultralytics:latest-jetson-jetpack6 python3 /work/m0_live.py

# 4. Stop the power log
tegrastats --stop
```

## Known issues

- The engine is built by TensorRT 10.7 inside the container; the host has TensorRT 10.3, so the
  engine only loads inside this container.
- Files the container writes into `~/edge-robot` are owned by `root` (the container runs as root).
  Workaround for now: `sudo chown -R $USER:$USER ~/edge-robot`.
- Run 2 has no power log; run 1's 6.0 W is the reference until it is re-measured.
