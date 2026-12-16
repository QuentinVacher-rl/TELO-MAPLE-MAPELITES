# Training and evaluation of MAPLE, without visualization
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y build-essential cmake git wget libglfw3-dev libglew-dev \
    libgl1-mesa-dev libx11-dev libxrandr-dev libxxf86vm-dev libxinerama-dev libxcursor-dev ffmpeg

WORKDIR /telo
COPY scripts scripts
COPY lib/stb_image_write.h lib/
RUN ./scripts/install_gegelati.sh && ./scripts/install_mujoco.sh

COPY CMakeLists.txt params_0.json ./
COPY src src
COPY mujoco_models mujoco_models
RUN mkdir -p bin logs && cd bin && cmake -DCMAKE_BUILD_TYPE=Release .. && cmake --build .
