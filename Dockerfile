FROM ubuntu:24.04 AS build
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential cmake git ca-certificates qtbase5-dev libqt5charts5-dev libfftw3-dev libeigen3-dev \
    python3-dev python3-venv
COPY requirements.txt /
RUN python3 -m venv /opt/venv && /opt/venv/bin/pip install --no-cache-dir -r /requirements.txt
RUN git clone --depth 1 --branch 1.9.5 https://github.com/berndporr/iir1 /iir1 \
    && cmake -S /iir1 -B /iir1/build -DCMAKE_BUILD_TYPE=Release -DIIR1_BUILD_TESTING=OFF \
    && cmake --build /iir1/build -j && cmake --install /iir1/build
RUN git clone --depth 1 --branch v1.17.7 https://github.com/sccn/liblsl /liblsl \
    && cmake -S /liblsl -B /liblsl/build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /liblsl/build -j && cmake --install /liblsl/build
COPY CMakeLists.txt /src/
COPY src /src/src
RUN cmake -S /src -B /src/build -DCMAKE_BUILD_TYPE=Release -DPython3_EXECUTABLE=/opt/venv/bin/python && cmake --build /src/build -j

FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    libqt5widgets5t64 libqt5charts5 libqt5printsupport5t64 libfftw3-double3 python3 libpython3.12t64 \
    xvfb x11vnc novnc websockify fonts-dejavu-core \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /usr/local/lib/libiir.so* /usr/local/lib/liblsl.so* /usr/local/lib/
COPY --from=build /opt/venv /opt/venv
COPY --from=build /src/build/SynapseVisionLab /usr/local/bin/
COPY docker/entrypoint.sh /entrypoint.sh
RUN ldconfig && chmod +x /entrypoint.sh
EXPOSE 6080
ENTRYPOINT ["/entrypoint.sh"]
