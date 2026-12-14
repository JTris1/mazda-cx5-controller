#!/bin/sh
# Builds the firmware in a container (Docker or Podman).
#   tools/docker-build.sh              build
#   tools/docker-build.sh run -t clean any other "pio" arguments
# Output: .pio/docker/build/lilygo_t_sim7670g_s3/firmware.bin
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
engine=${ENGINE:-$(command -v docker || command -v podman || true)}
[ -n "$engine" ] || { echo "Install Docker or Podman first." >&2; exit 1; }
for f in src/secrets.h src/tls_cert.h; do
  [ -f "$root/$f" ] || { echo "Missing $f (not in git, copy it from your backup)." >&2; exit 1; }
done

# The build context is only docker/, so nothing from the project can end up in the image.
"$engine" build -t cx5-build "$root/docker"

# Rootless Podman already maps the container's root to you; Docker needs to be told who you are.
case $("$engine" --version) in
  podman*) user= ;;
  *) user="--user $(id -u):$(id -g)" ;;
esac
[ $# -gt 0 ] || set -- run
# label=disable: lets the container read the project on SELinux systems without relabeling your files.
exec "$engine" run --rm $user --security-opt label=disable \
  -v "$root:/project" -v cx5-pio:/pio cx5-build "$@"
