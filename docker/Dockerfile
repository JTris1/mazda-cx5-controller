# Firmware build environment, the same on x86-64 and arm64. Only PlatformIO and what it needs live here.
# The project (with its secrets) is mounted at run time and never copied into the image; the toolchain
# (about 1 GB) is downloaded on the first build into the /pio volume. Use it through tools/docker-build.sh.
FROM docker.io/library/python:3.13-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends git ca-certificates \
 && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir platformio==6.1.18

ENV PLATFORMIO_CORE_DIR=/pio \
    PLATFORMIO_WORKSPACE_DIR=/project/.pio/docker \
    HOME=/tmp
# Writable by whichever user runs the build (a new volume copies these permissions).
RUN mkdir -p /pio && chmod 777 /pio

WORKDIR /project
ENTRYPOINT ["pio"]
CMD ["run"]
