# SynapseVisionLab - EEG Data Processor
# Overview
SynapseVisionLab is a cross-platform desktop application for viewing, processing, and analyzing electroencephalography (EEG) data. Built with C++ and Qt, it provides an intuitive interface for visualizing multi-channel EEG signals and applying various signal processing techniques.

# Docker
Build the image from the project folder:

    docker build -t synapsevisionlab .

Run it in your browser (works on Mac, Windows and Linux), then open http://localhost:6080/vnc.html and press Connect:

    docker run --rm -p 6080:6080 -v ~/Downloads:/data synapsevisionlab

Your files are in `/data` inside the app's Open dialog.

On Linux you can also show the window on your own desktop:

    xhost +local:docker
    docker run --rm -e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix -v ~/Downloads:/data synapsevisionlab

Build for both Intel/AMD (amd64) and Apple Silicon/ARM (arm64) and push to a registry (replace `youruser`):

    docker buildx create --use
    docker buildx build --platform linux/amd64,linux/arm64 -t youruser/synapsevisionlab:latest --push .
