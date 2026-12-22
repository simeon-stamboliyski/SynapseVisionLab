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

# Python / MNE (optional)
With the Python packages below, the app also opens BDF, BrainVision (.vhdr), EEGLAB (.set), FIF and XDF files and BIDS datasets, and gets automatic cleaning, guided processing, the Analysis menu and FIF/BrainVision/EEGLAB/MATLAB export. Without them it still builds, just without those.

    python3 -m venv ~/svl-venv && ~/svl-venv/bin/pip install -r requirements.txt
    cmake -DPython3_EXECUTABLE=$HOME/svl-venv/bin/python ..

Add `-DSVL_PYTHON=OFF` to build without Python.

# Batch processing
Tools > Batch process folder... runs a list of steps over every EEG file in a folder and saves EDF files to `<folder>/processed`. The same works without opening the window:

    SynapseVisionLab --batch ~/Downloads/eeg --steps bandpass:1:40,notch:50,avgref
    docker run --rm -v ~/Downloads:/data synapsevisionlab --batch /data --steps bandpass:1:40,notch:50

Use `--out <folder>` to save elsewhere. The steps:

| Step | What it does |
|---|---|
| `bandpass:1:40`, `notch:50`, `drift:0.5` | Filters, in Hz |
| `gain:2`, `offset:5`, `normalize`, `removedc` | Simple changes to every channel |
| `resample:250` | Changes the sampling rate |
| `avgref`, `rest`, `reference:Cz`, `reference:A1+A2` | References |
| `bipolar`, `laplacian`, `montage:transverse`, `montage:circle`, `montage:Fp1-F3 F3-C3` | Montages |
| `badchannels`, `ica`, `asr:20` | Automatic cleaning |
| `wavelet:1`, `pca:99` | Noise reduction |
| `markartifacts`, `cutbad`, `fillbad` | Marks bad segments, cuts them out or fills them in |
| `script:/path/file.py` | Runs your own Python script |

# Guided processing and analysis
Tools > Guided processing asks what you want to do, explains each step and shows the result. The Analysis menu has the quality report, power spectrum, head maps (flat and 3D), event responses (ERP), grand averages over recordings, rhythms around events (ERSP / ITC) and connectivity. Cleaning and head maps need standard channel names such as Fz, C3 or O2.

# Bad segments
Events whose name starts with `BAD` are bad segments. They are red on the chart and left out of averages. Mark them with Alt + drag on the chart or with Processing > Mark artifacts, then cut them out or fill them in from the same menu.

# Channel groups, colors and notes
View > Channel names, colors and notes. Names are saved in the recording. Groups, colors and notes are saved next to it in `<file>.channels.json`.

# Python scripts
Tools > Python script runs your own code on the open recording. The variable `raw` is the recording as an MNE Raw object, and `mne`, `np` and `plt` are ready to use. Only run scripts you trust, because they can do anything on your computer.

# Live streaming (optional)
Live > Start live stream records any EEG stream on the network that uses Lab Streaming Layer (LSL), with its markers as events. It needs liblsl when building: on macOS `brew install labstreaminglayer/tap/lsl`.

The Impedance panel shows electrode contact when the amplifier's LSL app sends a stream with "impedance" in its name or type. Values are read as kΩ, or as Ω if the stream says so.

# Windows package
After building with the Windows toolchain, this puts the exe and the DLLs it needs in one folder. The Windows build has no Python, so it has no cleaning, guided processing or Analysis menu results.

    cmake --install build-windows --prefix SynapseVisionLab-windows
