# PolaCalibration (RA-L 2022): calibration of RGB micro-grid polarimetric cameras.
# CPU only, about 2.5 minutes on 3 cores, 5 GB of RAM. The calibration images (0.6 GB) are part of the repository.
#
#   docker build -t polacalibration .
#   docker run --rm polacalibration
#
# Keep the AoLP images:
#   mkdir -p out && chmod a+w out
#   docker run --rm -e OUT_DIR=/out -v "$PWD/out:/out" polacalibration
#
# Your own images (angle_N_sample_M.png in <dir>/<experiment>, plus
# <dir>/testing_images/cars_1.png, which main.cpp always opens):
#   docker run --rm -v <dir>:/data:ro -v "$PWD/out:/out" -e HEADLESS_OUT=/out \
#     -e LD_PRELOAD=/opt/PolaCalibration/Code/build/libheadless_highgui.so \
#     polacalibration /opt/PolaCalibration/Code/build/polarimetric_calibration /data <experiment>
FROM ubuntu:20.04

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      bc build-essential cmake libopencv-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/PolaCalibration
COPY Code Code

# Upstream build, unchanged
RUN cmake -S Code -B Code/build && cmake --build Code/build -- -j3

# Evaluation program and the replacement of the windows
COPY docker docker
RUN SRC="Code/Src/LoadSaveExperiments/LoadSaveExperiments.cpp \
         Code/Src/PixelGainCalibration/SourceOrientationEstimator.cpp \
         Code/Src/PixelGainCalibration/SuperPixelCalibration.cpp" \
 && FLAGS="-std=c++11 -O3 -Wall -Wextra -I/usr/include/opencv4" \
 && LIBS="-lopencv_imgcodecs -lopencv_imgproc -lopencv_core" \
 && g++ ${FLAGS} -ICode/Inc docker/evaluate.cpp ${SRC} -o Code/build/evaluate ${LIBS} -lstdc++fs \
 && g++ ${FLAGS} -shared -fPIC docker/headless_highgui.cpp -o Code/build/libheadless_highgui.so ${LIBS}

RUN useradd -m demo
USER demo
CMD ["/opt/PolaCalibration/docker/run_demo.sh"]
