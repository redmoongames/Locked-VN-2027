FROM debian:trixie-slim
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends ca-certificates cmake ninja-build git g++-mingw-w64-x86-64-posix python3 && rm -rf /var/lib/apt/lists/*
WORKDIR /work
