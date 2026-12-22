import io
import re

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import mne
import numpy as np

mne.set_log_level("ERROR")

BANDS = {"Delta": (1, 4), "Theta": (4, 8), "Alpha": (8, 13), "Beta": (13, 30), "Gamma": (30, 45)}
NOT_EEG = re.compile(r"eog|ecg|ekg|emg|status|trig|resp|spo2|pleth|marker|stim", re.I)
NAME_EXTRAS = re.compile(r"^eeg\s+|[-_ ]+(ref|le|re|avg|a1|a2|m1|m2)$|[.\s]")


def prepare(raw):
    montage = mne.channels.make_standard_montage("standard_1005")
    known = {name.lower(): name for name in montage.ch_names}
    rename = {}
    for ch in raw.ch_names:
        name = known.get(NAME_EXTRAS.sub("", ch.lower()))
        if name and name not in rename.values():
            rename[ch] = name
    others = [ch for ch in raw.ch_names if ch not in rename and NOT_EEG.search(ch)]

    raw = raw.copy()
    raw.set_channel_types({ch: "misc" for ch in others})
    raw.rename_channels(rename)
    raw.set_montage(montage, on_missing="ignore")
    return raw


def placed(raw):
    names = []
    for ch, kind in zip(raw.info["chs"], raw.get_channel_types()):
        position = ch["loc"][:3]
        if kind == "eeg" and np.isfinite(position).all() and np.any(position):
            names.append(ch["ch_name"])
    return names


def need_positions(raw, count=8):
    names = placed(raw)
    if len(names) < count:
        raise ValueError(f"This needs at least {count} channels with standard names such as Fz, C3 or O2. "
                         f"Found {len(names)}.")
    return names


def highpassed(raw):
    eeg = raw.copy().pick("eeg")
    data = mne.filter.filter_data(eeg.get_data() * 1e6, raw.info["sfreq"], 1, None)
    return eeg.ch_names, data


def in_seconds(data, sfreq):
    size = int(sfreq)
    seconds = data.shape[1] // size
    return data[:, :seconds * size].reshape(len(data), seconds, size)


def robust_sd(data, axis=None):
    middle = np.median(data, axis=axis, keepdims=True)
    return 1.4826 * np.median(np.abs(data - middle), axis=axis)


def robust_z(values):
    return (values - np.median(values)) / max(robust_sd(values), 1e-9)


def welch(data, sfreq, seconds=2):
    size = min(int(seconds * sfreq), data.shape[-1])
    power, freqs = mne.time_frequency.psd_array_welch(
        data, sfreq, fmin=0, fmax=sfreq / 2, n_fft=size, n_overlap=size // 2)
    return freqs, power


def as_text(value):
    return value if isinstance(value, str) else f"{value:.4g}"


def finish(fig, text, header=(), rows=()):
    picture = io.BytesIO()
    fig.savefig(picture, format="png", dpi=150, bbox_inches="tight")
    plt.close("all")
    return {
        "text": text,
        "png": picture.getvalue(),
        "header": list(header),
        "rows": [[as_text(cell) for cell in row] for row in rows],
    }
