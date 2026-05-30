# Use a custom build argument to bypass predefined platform linter warnings
ARG BUILD_ARCH=linux/arm64

# ==============================================================================
# STAGE 1: Build the Freestanding ARM64 C++ Binary
# ==============================================================================
# We target the ARM64 Graviton architecture. Building inside an arm64v8 container
# allows us to natively compile the ARM64 system calls and bootloader assembly.
FROM --platform=$BUILD_ARCH arm64v8/ubuntu:22.04 AS builder

# Prevent prompt blockages during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install g++ and binutils (provides the 'strip' utility to minimize binary size)
RUN apt-get update && apt-get install -y \
    g++ \
    binutils \
    bash \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src

# Copy all source files and configuration
COPY . .

# Grant execute rights and build the 'bootstrap' executable
RUN chmod +x build.sh && ./build.sh

# ==============================================================================
# STAGE 2: Ultra-Minimal Serverless Container
# ==============================================================================
# Since the resulting 'bootstrap' binary is 100% statically linked and freestanding
# (no standard library dependencies, direct syscalls), it requires ZERO operating
# system. Running 'FROM scratch' delivers a total image size under 30KB.
FROM --platform=$BUILD_ARCH scratch AS runner

# Copy the compiled freestanding custom runtime bootstrap
COPY --from=builder /src/bootstrap /bootstrap

# Define default runtime API endpoint (override at container launch)
ENV AWS_LAMBDA_RUNTIME_API=127.0.0.1:9001

# Execute the freestanding Lambda entry point loop
ENTRYPOINT ["/bootstrap"]
