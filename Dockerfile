# Development environment for C++ CMake project
FROM ubuntu:22.04

# Install build essentials and CMake
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    && rm -rf /var/lib/apt/lists/*

# Create a working directory
WORKDIR /workspace

# Copy project files
COPY . /workspace/

# Default to bash shell
CMD ["/bin/bash"]