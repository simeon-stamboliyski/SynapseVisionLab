import re
from pathlib import Path

import mne
import numpy as np

BIDS_NAME = re.compile(r"^sub-[^_]+_.*_?eeg\.\w+$")


def bids_root(path):
    if BIDS_NAME.match(path.name):
        for folder in path.parents:
            if (folder / "dataset_description.json").exists():
                return folder
    return None


def read(path):
    path = Path(path)
    if path.suffix.lower() == ".xdf":
        return read_xdf(path)
    root = bids_root(path)
    if root:
        from mne_bids import get_bids_path_from_fname, read_raw_bids
        return read_raw_bids(get_bids_path_from_fname(path)).load_data()
    return mne.io.read_raw(path, preload=True)


def channel_details(stream):
    count = int(stream["info"]["channel_count"][0])
    names = [f"CH{i + 1}" for i in range(count)]
    units = [""] * count
    try:
        channels = stream["info"]["desc"][0]["channels"][0]["channel"]
    except (KeyError, IndexError, TypeError):
        return names, units
    for i, channel in enumerate(channels[:count]):
        names[i] = (channel.get("label") or [names[i]])[0] or names[i]
        units[i] = ((channel.get("unit") or [""])[0] or "").lower()
    return names, units


def to_volts(unit):
    if unit in ("v", "volt", "volts"):
        return 1.0
    if unit in ("mv", "millivolt", "millivolts"):
        return 1e-3
    return 1e-6


def read_xdf(path):
    import pyxdf
    streams, _ = pyxdf.load_xdf(str(path))
    signals = [s for s in streams if float(s["info"]["nominal_srate"][0]) > 0 and len(s["time_stamps"])]
    if not signals:
        raise ValueError("This XDF file has no signal with a fixed sampling rate.")
    eeg = [s for s in signals if s["info"]["type"][0].lower() == "eeg"]
    main = (eeg or signals)[0]

    names, units = channel_details(main)
    data = np.asarray(main["time_series"], float).T * np.array([to_volts(u) for u in units])[:, None]
    info = mne.create_info(names, float(main["info"]["nominal_srate"][0]), "eeg")
    raw = mne.io.RawArray(data, info)

    start = main["time_stamps"][0]
    events = []
    for stream in streams:
        if stream["info"]["channel_format"][0] == "string":
            for time, marker in zip(stream["time_stamps"], stream["time_series"]):
                if start <= time <= main["time_stamps"][-1]:
                    events.append((time - start, 0.0, marker[0]))
    if events:
        raw.set_annotations(mne.Annotations(*zip(*sorted(events))))
    return raw


def save(raw, path):
    if path.endswith(".fif"):
        raw.save(path, overwrite=True)
    elif path.endswith(".mat"):
        save_mat(raw, path)
    else:
        mne.export.export_raw(path, raw, overwrite=True)
    return {"text": "Saved " + path}


def save_mat(raw, path):
    from scipy.io import savemat
    notes = raw.annotations
    savemat(path, {
        "data": raw.get_data() * 1e6,
        "srate": raw.info["sfreq"],
        "labels": np.array(raw.ch_names, object),
        "event_onset": notes.onset,
        "event_duration": notes.duration,
        "event_label": np.array(notes.description, object),
    })


def export_bids(raw, folder, subject, task):
    from mne_bids import BIDSPath, write_raw_bids
    from svl_helpers import NOT_EEG
    subject = re.sub(r"[^A-Za-z0-9]", "", subject)
    task = re.sub(r"[^A-Za-z0-9]", "", task)
    if not subject or not task:
        raise ValueError("The person and the task each need a name made of letters or digits.")
    raw.set_channel_types({ch: "misc" for ch in raw.ch_names if NOT_EEG.search(ch)})
    raw.info["line_freq"] = 50
    where = BIDSPath(subject=subject, task=task, datatype="eeg", root=folder)
    write_raw_bids(raw, where, format="BrainVision", allow_preload=True, overwrite=True)
    return {"text": f"Saved to {where.directory}"}
