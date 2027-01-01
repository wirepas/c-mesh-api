# Not Alpine: there is no grpcio-tools package for Alpine on ARM
FROM python:3.10-slim-bookworm AS builder

RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev cmake make libpaho-mqtt-dev
# For the nanopb generator
COPY lib/wpc_proto/tools/requirements.txt /tmp/
RUN pip install --no-cache-dir -r /tmp/requirements.txt

RUN useradd --create-home wirepas

USER wirepas

WORKDIR /home/wirepas

COPY --chown=wirepas ./ /home/wirepas/c-mesh-api
RUN cmake -S /home/wirepas/c-mesh-api/example/linux/gw-example -B build
RUN cmake --build build

# Build the final image
FROM debian:bookworm-slim

ARG GATEWAY_BUILD_SHA1=unset

RUN useradd --create-home --groups dialout wirepas

RUN apt-get update && apt-get install -y --no-install-recommends libpaho-mqtt1.3 && rm -rf /var/lib/apt/lists/*

USER wirepas

# Copy the built binary
COPY --from=builder /home/wirepas/build/gw-example /usr/local/bin/gw-example

ENTRYPOINT ["gw-example"]

LABEL com.wirepas.tiny_gateway.build.sha1="${GATEWAY_BUILD_SHA1}"
