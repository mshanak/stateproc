# Stage 1: Build
FROM gcc:15.2.0 

# Install necessary runtime libraries
RUN apt-get update && apt-get install -y \
    libpcap-dev\
    libjson-c-dev \
    && rm -rf /var/lib/apt/lists/*

RUN ln -s /usr/include/json-c/ /usr/include/json
# Set the working directory
WORKDIR /shared_lib

COPY . .
RUN make clean
RUN make
RUN make install

RUN ls -la /usr/local/lib/

# # Build the leader target
# # RUN bash ./sdmbn_build.sh

# # Stage 2: Runtime
# FROM debian:latest

# # Set the working directory
# WORKDIR /app

# # Copy the compiled binaries from the build stage
# COPY --from=build /shared_lib/libsdmbn.so /usr/local/lib/libsdmbn.so
# COPY --from=build /shared_lib/SDMBN.h /usr/local/include/SDMBN.h
