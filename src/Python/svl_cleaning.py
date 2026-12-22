import mne
import numpy as np
from scipy.signal import find_peaks

from svl_helpers import (highpassed, in_seconds, need_positions, placed, prepare, robust_sd, robust_z)


def put_back(cleaned, original):
    data = original.get_data()
    data[[original.ch_names.index(ch) for ch in cleaned.ch_names]] = cleaned.get_data()
    return data * 1e6


def neighbour_match(data, sfreq):
    matches = []
    for second in in_seconds(data, sfreq).transpose(1, 0, 2):
        with np.errstate(all="ignore"):
            similar = np.abs(np.nan_to_num(np.corrcoef(second)))
        np.fill_diagonal(similar, 0)
        matches.append(np.sort(similar, axis=1)[:, -2:].mean(axis=1))
    return np.median(matches, axis=0)


def bad_channels(raw):
    names, data = highpassed(raw)
    size = robust_sd(data, axis=1)
    typical = np.median(size)
    loudness = robust_z(np.log(size + 1e-9))
    hiss = robust_z(np.std(np.diff(data, axis=1), axis=1) / (np.std(data, axis=1) + 1e-9))
    match = neighbour_match(data, raw.info["sfreq"])

    bads = {}
    for i, ch in enumerate(names):
        if size[i] < max(0.1, 0.05 * typical):
            bads[ch] = "flat, no signal"
        elif loudness[i] > 5 and size[i] > 2 * typical:
            bads[ch] = "much louder than the others"
        elif hiss[i] > 5 and match[i] < 0.6:
            bads[ch] = "mostly high-frequency noise"
        elif match[i] < 0.4:
            bads[ch] = "does not match any other channel"
    return bads


def list_bads(bads):
    return ", ".join(f"{ch} ({reason})" for ch, reason in bads.items())


def repair_channels(raw):
    raw = prepare(raw)
    bads = bad_channels(raw)
    if not bads:
        return {"text": "No bad channels found. Nothing was changed."}

    where = placed(raw)
    fix = [ch for ch in bads if ch in where]
    if len(where) - len(fix) < 4:
        fix = []
    text = f"Bad channels: {list_bads(bads)}. Rebuilt {len(fix)} of {len(bads)} from their neighbours."
    if len(fix) < len(bads):
        text += (" The rest have no known position on the head, or too few good neighbours, "
                 "so they were left as they are.")
    if not fix:
        return {"text": text}

    raw.info["bads"] = fix
    raw.interpolate_bads()
    return {"data": raw.get_data() * 1e6, "text": text}


def remove_artifacts(raw):
    from mne_icalabel import label_components
    original = raw
    raw = prepare(raw)
    names = need_positions(raw)
    old_names = dict(zip(raw.ch_names, original.ch_names))
    sfreq = raw.info["sfreq"]

    eeg = raw.copy().pick(names).set_eeg_reference("average")
    filtered = eeg.copy().filter(1, 100 if sfreq > 202 else None)
    ica = mne.preprocessing.ICA(n_components=0.99, method="infomax", fit_params={"extended": True},
                                random_state=0, max_iter="auto")
    ica.fit(filtered, decim=max(1, int(sfreq // 200)))
    found = label_components(filtered, ica, method="iclabel")

    drop = []
    kinds = {}
    for i, (label, certainty) in enumerate(zip(found["labels"], found["y_pred_proba"])):
        if label not in ("brain", "other") and certainty > 0.8:
            drop.append(i)
            kinds[label] = kinds.get(label, 0) + 1
    ica.apply(eeg, exclude=drop)
    eeg.rename_channels({ch: old_names[ch] for ch in names})

    text = f"Split the signal into {ica.n_components_} sources and checked what each one is. "
    if drop:
        text += "Removed " + ", ".join(f"{count} {kind}" for kind, count in kinds.items()) + "."
    else:
        text += "None was clearly an artifact, so none was removed."
    return {"data": put_back(eeg, original), "text": text + " Channels are now referenced to their average."}


def remove_bursts(raw, cutoff=20):
    from asrpy import ASR
    original = raw
    raw = prepare(raw)
    old_names = dict(zip(raw.ch_names, original.ch_names))
    eeg = raw.pick("eeg").filter(0.5, None)
    asr = ASR(sfreq=eeg.info["sfreq"], cutoff=cutoff)
    asr.fit(eeg)
    fixed = asr.transform(eeg)

    before = eeg.get_data()
    change = np.abs(before - fixed.get_data())
    touched = np.any(change > 0.5 * np.std(before, axis=1, keepdims=True), axis=0)
    fixed.rename_channels({ch: old_names[ch] for ch in fixed.ch_names})
    return {"data": put_back(fixed, original),
            "text": f"Repaired short bursts in {100 * touched.mean():.1f}% of the recording. "
                    "Slow drifts below 0.5 Hz were removed too."}


def swing_limit(swings):
    return np.clip(3 * np.median(swings), 150, 400)


def spans(mask, sfreq, pad):
    pieces = []
    for sample in np.flatnonzero(mask) / sfreq:
        if pieces and sample - pad <= pieces[-1][1]:
            pieces[-1][1] = sample + pad
        else:
            pieces.append([max(0.0, sample - pad), sample + pad])
    end = len(mask) / sfreq
    return [(start, min(stop, end) - start) for start, stop in pieces]


def find_blinks(names, data, sfreq):
    front = [i for i, ch in enumerate(names) if ch in ("Fp1", "Fp2", "Fpz", "AF7", "AF8")]
    mask = np.zeros(data.shape[1], bool)
    if front:
        slow = mne.filter.filter_data(data[front].mean(axis=0), sfreq, None, 10)
        height = max(60, 5 * robust_sd(slow))
        mask[find_peaks(slow, height=height, distance=int(0.3 * sfreq))[0]] = True
    return spans(mask, sfreq, 0.2)


def find_muscle(data, sfreq):
    top = min(100, sfreq / 2 - 5)
    if top < 45:
        return []
    fast = np.abs(mne.filter.filter_data(data, sfreq, 30, top))
    strength = np.median(fast / (np.median(fast, axis=1, keepdims=True) + 1e-9), axis=0)
    size = max(1, int(0.2 * sfreq))
    smooth = np.convolve(strength, np.ones(size) / size, mode="same")
    return spans(robust_z(smooth) > 6, sfreq, 0.1)


def find_pops(data, sfreq):
    size = max(2, int(0.05 * sfreq))
    window = np.ones(size) / size
    limit = np.maximum(100, 8 * robust_sd(np.diff(data, axis=1), axis=1))
    count = np.zeros(data.shape[1])
    for channel, top in zip(data, limit):
        level = np.convolve(channel, window, mode="valid")
        change = np.abs(level[size:] - level[:-size])
        shift = np.zeros(len(channel))
        shift[size:len(level)] = np.where(change > 5 * np.median(change), change, 0)
        step = np.abs(np.diff(channel, prepend=channel[0]))
        count += (step > top) & (shift > 0.7 * step)
    return spans((count > 0) & (count <= max(1, len(data) // 10)), sfreq, 0.1)


def find_clipping(raw, sfreq):
    data = raw.get_data(picks="eeg") * 1e6
    length = max(5, int(0.02 * sfreq))
    mask = np.zeros(data.shape[1], bool)
    for channel in data:
        if np.ptp(channel) < 1:
            continue
        for edge in (channel.min(), channel.max()):
            stuck = np.convolve(channel == edge, np.ones(length), mode="same")
            mask |= stuck >= length
    return spans(mask, sfreq, 0.05)


def find_movement(data, sfreq):
    swings = np.ptp(in_seconds(data, sfreq), axis=2)
    disturbed = np.mean(swings > swing_limit(swings), axis=0) > 0.1
    return [(float(second), 1.0) for second in np.flatnonzero(disturbed)]


def mark_artifacts(raw):
    raw = prepare(raw)
    sfreq = raw.info["sfreq"]
    names, data = highpassed(raw)
    found = {
        "BAD_blink": find_blinks(names, data, sfreq),
        "BAD_muscle": find_muscle(data, sfreq),
        "BAD_pop": find_pops(data, sfreq),
        "BAD_clipping": find_clipping(raw, sfreq),
        "BAD_movement": find_movement(data, sfreq),
    }
    events = [(a["onset"], a["duration"], a["description"])
              for a in raw.annotations if a["description"] not in found]
    marked = np.zeros(data.shape[1], bool)
    for label, pieces in found.items():
        for start, length in pieces:
            events.append((start, length, label))
            marked[int(start * sfreq):int((start + length) * sfreq)] = True

    counts = ", ".join(f"{len(pieces)} {label[4:]}" for label, pieces in found.items())
    return {"events": sorted(events),
            "text": f"Marked {counts}. Together that is {100 * marked.mean():.0f}% of the recording. "
                    "Nothing was removed. Check the marks, then cut them out or fill them in."}


def resample(raw, rate=250):
    old = raw.info["sfreq"]
    raw = raw.copy().resample(rate)
    return {"data": raw.get_data() * 1e6, "rate": float(rate),
            "text": f"Changed the sampling rate from {old:g} to {rate:g} Hz."}


def remove_drift(raw, cutoff=0.5):
    data = mne.filter.filter_data(raw.get_data() * 1e6, raw.info["sfreq"], cutoff, None)
    return {"data": data, "text": f"Removed drifts slower than {cutoff:g} Hz."}


def wavelet_denoise(raw, strength=1):
    import pywt
    data = raw.get_data() * 1e6
    levels = min(pywt.dwt_max_level(data.shape[1], "db4"), int(np.log2(raw.info["sfreq"])) - 1)
    cleaned = np.empty_like(data)
    for i, channel in enumerate(data):
        smooth, *details = pywt.wavedec(channel, "db4", level=levels)
        noise = robust_sd(details[-1])
        for level, detail in enumerate(details):
            signal = np.sqrt(max(np.var(detail) - noise ** 2, 1e-12))
            details[level] = pywt.threshold(detail, strength * noise ** 2 / signal, "soft")
        cleaned[i] = pywt.waverec([smooth, *details], "db4")[:len(channel)]
    removed = 100 * np.var(data - cleaned) / max(np.var(data), 1e-12)
    return {"data": cleaned, "text": f"Removed small random noise, {removed:.1f}% of the signal's power."}


def reduce_pca(raw, keep=99):
    original = raw
    prepared = prepare(raw)
    data = prepared.get_data(picks="eeg")
    names = [ch for ch, kind in zip(original.ch_names, prepared.get_channel_types()) if kind == "eeg"]
    mean = data.mean(axis=1, keepdims=True)
    parts, sizes, courses = np.linalg.svd(data - mean, full_matrices=False)
    share = 100 * np.cumsum(sizes ** 2) / np.sum(sizes ** 2)
    count = min(int(np.searchsorted(share, keep)) + 1, len(sizes))

    full = original.get_data()
    places = [original.ch_names.index(ch) for ch in names]
    full[places] = (parts[:, :count] * sizes[:count]) @ courses[:count] + mean
    return {"data": full * 1e6,
            "text": f"Kept the {count} strongest of {len(sizes)} patterns, "
                    f"which hold {share[count - 1]:.1f}% of the signal."}


def rest_reference(raw):
    original = raw
    raw = prepare(raw)
    names = need_positions(raw)
    old_names = dict(zip(raw.ch_names, original.ch_names))
    eeg = raw.pick(names)
    head = mne.make_sphere_model("auto", "auto", eeg.info)
    sources = mne.setup_volume_source_space(sphere=head, exclude=30.0, pos=15.0)
    forward = mne.make_forward_solution(eeg.info, trans=None, src=sources, bem=head)
    eeg.set_eeg_reference("REST", forward=forward)
    eeg.rename_channels({ch: old_names[ch] for ch in names})
    return {"data": put_back(eeg, original),
            "text": "Channels are now referenced to a point far from the head (REST)."}
