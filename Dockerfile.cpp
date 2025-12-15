# C++ development sandbox for Claude Code
FROM claude-sandbox-base:latest

# Install C++ toolchain and build tools
RUN apt-get update && apt-get install -y \
    build-essential \
    gcc \
    g++ \
    clang \
    clang-format \
    clang-tidy \
    cmake \
    ninja-build \
    make \
    gdb \
    lldb \
    valgrind \
    pkg-config \
    libgtest-dev \
    libgmock-dev \
    libboost-all-dev \
    && rm -rf /var/lib/apt/lists/*

# Build and install Google Test
RUN cd /usr/src/gtest && cmake . && make && cp lib/*.a /usr/lib/

# Install vcpkg for package management
RUN git clone https://github.com/Microsoft/vcpkg.git /opt/vcpkg \
    && /opt/vcpkg/bootstrap-vcpkg.sh
ENV PATH="/opt/vcpkg:${PATH}"
ENV VCPKG_ROOT="/opt/vcpkg"

# Verify installations
RUN gcc --version && g++ --version && clang --version && cmake --version && git --version && gh --version

ENTRYPOINT ["claude", "--dangerously-skip-permissions"]
