FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      git-core gnupg flex bison build-essential zip curl ca-certificates \
      zlib1g-dev libc6-dev-i386 libncurses5 lib32ncurses5-dev x11proto-core-dev \
      libx11-dev lib32z1-dev libgl1-mesa-dev libxml2-utils xsltproc unzip fontconfig \
      python-is-python3 python3 python3-pip openjdk-21-jdk \
      qemu-system-arm qemu-user-static \
      nftables iproute2 wireguard-tools tor \
      pkg-config libssl-dev libudev-dev libcap-dev libdbus-1-dev libdrm-dev \
      protobuf-compiler ccache cmake ninja-build \
 && rm -rf /var/lib/apt/lists/*
RUN curl -fsSL https://storage.googleapis.com/git-repo-downloads/repo -o /usr/local/bin/repo \
 && chmod +x /usr/local/bin/repo
RUN curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y \
        --profile minimal --default-toolchain stable -t aarch64-unknown-linux-gnu
ENV PATH=/root/.cargo/bin:$PATH
RUN cargo install --locked avbroot
WORKDIR /work
