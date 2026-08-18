FROM ubuntu:22.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    libcurl4-openssl-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . /app

RUN rm -rf /app/build && cmake -S /app -B /app/build -DBUILD_TESTS=OFF && cmake --build /app/build

ENTRYPOINT ["/app/build/local_llm_operator"]
