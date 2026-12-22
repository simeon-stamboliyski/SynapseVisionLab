import matplotlib.pyplot as plt
import mne
import numpy as np

from svl_cleaning import bad_channels, list_bads, swing_limit
from svl_helpers import (BANDS, finish, highpassed, in_seconds, need_positions, placed, prepare, welch)


def mains_hum(data, sfreq):
    freqs, power = welch(data, sfreq)
    power = np.median(power, axis=0)
    hum, mains = 0.0, 50
    for line in (50, 60):
        if line + 5 >= sfreq / 2:
            continue
        distance = np.abs(freqs - line)
        surroundings = np.median(power[(distance > 2) & (distance < 5)])
        strength = 10 * np.log10(power[distance <= 1].max() / surroundings)
        if strength > hum:
            hum, mains = strength, line
    return hum, mains


def quality_word(score):
    if score >= 80:
        return "good"
    if score >= 50:
        return "usable, cleaning recommended"
    return "poor"


def quality(raw):
    raw = prepare(raw)
    sfreq = raw.info["sfreq"]
    names, data = highpassed(raw)
    bads = bad_channels(raw)
    good = [i for i, ch in enumerate(names) if ch not in bads] or list(range(len(names)))

    swings = np.ptp(in_seconds(data, sfreq), axis=2)
    limit = swing_limit(swings[good])
    disturbed = np.mean(swings[good] > limit, axis=0) > 0.1
    bad_time = 100 * disturbed.mean()
    bad_share = 100 * len(bads) / len(names)
    hum, mains = mains_hum(data[good], sfreq)
    score = 100 - min(40, 2 * bad_share) - min(40, bad_time) - min(20, max(0, hum - 3))

    listed = f": {list_bads(bads)}" if bads else ""
    advice = "a notch filter would help" if hum > 10 else "nothing to worry about"
    text = (f"Quality score: {score:.0f} out of 100 ({quality_word(score)}).\n"
            f"Bad channels: {len(bads)} of {len(names)} ({bad_share:.0f}%){listed}.\n"
            f"Disturbed time: {bad_time:.1f}% of the seconds have jumps over {limit:.0f} µV in several channels.\n"
            f"Mains hum: {hum:.0f} dB above its surroundings at {mains} Hz, {advice}.\n"
            "The score starts at 100 and loses up to 40 points for bad channels, 40 for disturbed time "
            "and 20 for hum. It is this app's own guide, not a clinical standard.")

    fig, ax = plt.subplots(figsize=(10, max(4, len(names) * 0.13)))
    image = ax.imshow(swings, aspect="auto", cmap="viridis", vmin=0, vmax=limit, interpolation="nearest")
    ax.set_yticks(range(len(names)), names, fontsize=7)
    ax.set(xlabel="Time (s)", title="Signal swing per second")
    fig.colorbar(image, label="Peak to peak (µV)")
    rows = [[ch, np.median(swings[i]), swings[i].max(), bads.get(ch, "ok")] for i, ch in enumerate(names)]
    return finish(fig, text, ["Channel", "Typical swing (µV)", "Largest swing (µV)", "Verdict"], rows)


def band_powers(raw):
    freqs, power = welch(raw.get_data(picks="eeg") * 1e6, raw.info["sfreq"])
    width = freqs[1] - freqs[0]
    bands = {}
    for band, (low, high) in BANDS.items():
        if low < raw.info["sfreq"] / 2:
            bands[band] = power[:, (freqs >= low) & (freqs < high)].sum(axis=1) * width
    return freqs, power, bands


def band_table(names, bands):
    header = ["Channel"] + [f"{band} (µV²)" for band in bands]
    rows = [[ch] + [power[i] for power in bands.values()] for i, ch in enumerate(names)]
    return header, rows


def clearest_rhythm(freqs, power):
    use = (freqs >= 5) & (freqs <= 30)
    x, y = np.log(freqs[use]), np.log(power[use])
    bump = y - np.polyval(np.polyfit(x, y, 1), x)
    return freqs[use][bump.argmax()] if bump.max() > 0.4 else None


def spectrum(raw):
    raw = prepare(raw).pick("eeg")
    freqs, power, bands = band_powers(raw)
    mean = power.mean(axis=0)
    show = (freqs >= 1) & (freqs <= 45)
    fig, ax = plt.subplots(figsize=(10, 5))
    ax.plot(freqs[show], 10 * np.log10(power[:, show].T + 1e-12), lw=0.6, alpha=0.4)
    ax.plot(freqs[show], 10 * np.log10(mean[show]), "k", lw=2, label="Average")
    ax.set(xlabel="Frequency (Hz)", ylabel="Power (dB, µV²/Hz)", title="Power spectrum, one line per channel")
    ax.legend()

    total = sum(bands.values())
    share = {band: 100 * np.mean(p / total) for band, p in bands.items()}
    listed = ", ".join(f"{band} {percent:.0f}%" for band, percent in share.items())
    text = f"Share of the signal in each rhythm: {listed}. {max(share, key=share.get)} is the largest."
    peak = clearest_rhythm(freqs, mean)
    if peak:
        text += f" The clearest rhythm peaks at {peak:.1f} Hz."
    return finish(fig, text, *band_table(raw.ch_names, bands))


def head_maps(raw):
    raw = prepare(raw)
    raw.pick(need_positions(raw))
    bands = band_powers(raw)[2]
    fig, axes = plt.subplots(1, len(bands), figsize=(3 * len(bands), 3.4))
    strongest = []
    for ax, (band, power) in zip(axes, bands.items()):
        low, high = BANDS[band]
        image, _ = mne.viz.plot_topomap(10 * np.log10(power), raw.info, axes=ax, show=False, cmap="viridis")
        ax.set_title(f"{band} {low}-{high} Hz")
        fig.colorbar(image, ax=ax, shrink=0.6, label="dB (µV²)")
        strongest.append(f"{band} at {raw.ch_names[int(np.argmax(power))]}")
    text = "Seen from above, nose at the top. Strongest spots: " + ", ".join(strongest) + "."
    return finish(fig, text, *band_table(raw.ch_names, bands))


def head_directions(raw):
    points = np.array([ch["loc"][:3] for ch in raw.info["chs"]])
    sums = np.column_stack([2 * points, np.ones(len(points))])
    centre = np.linalg.lstsq(sums, (points ** 2).sum(axis=1), rcond=None)[0][:3]
    points = points - centre
    return points / np.linalg.norm(points, axis=1, keepdims=True)


def head_maps_3d(raw, band="Alpha"):
    from scipy.interpolate import RBFInterpolator
    raw = prepare(raw)
    raw.pick(need_positions(raw))
    power = 10 * np.log10(band_powers(raw)[2][band])
    spots = head_directions(raw)

    around, down = np.meshgrid(np.linspace(0, 2 * np.pi, 90), np.linspace(0, 0.62 * np.pi, 45))
    x, y, z = np.sin(down) * np.cos(around), np.sin(down) * np.sin(around), np.cos(down)
    ball = np.column_stack([x.ravel(), y.ravel(), z.ravel()])
    surface = RBFInterpolator(spots, power, smoothing=0.01)(ball)
    scale = plt.Normalize(power.min(), power.max())
    colors = plt.cm.viridis(scale(surface.reshape(x.shape)))

    fig = plt.figure(figsize=(14, 4))
    views = {"Left": (10, 180), "Top (nose up)": (90, -90), "Right": (10, 0), "Back": (10, -90)}
    for i, (name, (up, turn)) in enumerate(views.items()):
        ax = fig.add_subplot(1, 4, i + 1, projection="3d")
        ax.plot_surface(x, y, z, facecolors=colors, rstride=1, cstride=1, shade=False)
        ax.plot([-0.12, 0, 0.12], [0.98, 1.2, 0.98], [-0.1, -0.1, -0.1], "k", lw=3)
        ax.view_init(up, turn)
        ax.set_aspect("equal")
        ax.set_axis_off()
        ax.set_title(name)
    low, high = BANDS[band]
    fig.colorbar(plt.cm.ScalarMappable(scale, "viridis"), ax=fig.axes, shrink=0.7, label="dB (µV²)")
    text = (f"{band} ({low}-{high} Hz) on a round head. The black mark is the nose. "
            f"Strongest at {raw.ch_names[int(power.argmax())]}, "
            f"weakest at {raw.ch_names[int(power.argmin())]}.")
    rows = [[ch, power[i]] for i, ch in enumerate(raw.ch_names)]
    return finish(fig, text, ["Channel", f"{band} (dB)"], rows)


def cut_epochs(raw, event, tmin, tmax, baseline):
    events, ids = mne.events_from_annotations(raw)
    if event:
        ids = {label: number for label, number in ids.items() if label == event}
    if not ids:
        raise ValueError("This recording has no such event. Add events in the Events panel first.")
    epochs = mne.Epochs(raw, events, ids, tmin, tmax, baseline=baseline, picks="eeg", preload=True,
                        event_repeated="drop", reject_by_annotation=True)
    if not len(epochs):
        raise ValueError("No event has enough clean data around it for this time window.")
    return epochs


def pick_channel(raw, channel):
    names = raw.copy().pick("eeg").ch_names
    if 0 <= channel < len(raw.ch_names) and raw.ch_names[channel] in names:
        return raw.ch_names[channel]
    return "Cz" if "Cz" in names else names[0]


def plot_average(ax, times, curves, label):
    mean = curves.mean(axis=0)
    error = curves.std(axis=0, ddof=min(1, len(curves) - 1)) / np.sqrt(len(curves))
    ax.plot(times, mean, label=label)
    ax.fill_between(times, mean - error, mean + error, alpha=0.2)


def label_event_plot(ax, title):
    ax.axvline(0, color="k", lw=0.8)
    ax.set(xlabel="Time from event (s)", ylabel="µV", title=title)
    ax.legend()


def plot_one_event(average, event):
    names = placed(average)
    if len(names) < 8:
        return average.plot(show=False)
    return average.copy().pick(names).plot_joint(show=False, title=f"Average response to {event}")


def plot_all_events(epochs, labels, channel):
    fig, ax = plt.subplots(figsize=(10, 5))
    for label in labels:
        curves = epochs[label].get_data(picks=channel)[:, 0] * 1e6
        plot_average(ax, epochs.times, curves, f"{label} ({len(curves)} trials)")
    label_event_plot(ax, f"Average response at {channel}")
    return fig


def peaks(average):
    after = average.times > 0
    data = average.data[:, after] * 1e6
    at = np.abs(data).argmax(axis=1)
    return data[np.arange(len(data)), at], 1000 * average.times[after][at]


def erp(raw, event="", channel=-1, tmin=-0.2, tmax=0.8):
    raw = prepare(raw)
    epochs = cut_epochs(raw, event, tmin, tmax, (None, 0))
    averages = {label: epochs[label].average() for label in epochs.event_id if len(epochs[label])}
    if event:
        fig = plot_one_event(averages[event], event)
    else:
        fig = plot_all_events(epochs, averages, pick_channel(raw, channel))

    rows, text = [], []
    for label, average in averages.items():
        size, time = peaks(average)
        rows += [[label, ch, size[i], time[i]] for i, ch in enumerate(average.ch_names)]
        top = int(np.abs(size).argmax())
        text.append(f"{label}: average of {average.nave} trials, largest response {size[top]:.1f} µV "
                    f"at {average.ch_names[top]}, {time[top]:.0f} ms after the event.")
    if min(average.nave for average in averages.values()) < 30:
        text.append("Fewer than 30 trials, so treat the shape with care.")
    return finish(fig, " ".join(text), ["Event", "Channel", "Peak (µV)", "Peak time (ms)"], rows)


def grand_average(raw, paths, event="", channel=-1, tmin=-0.2, tmax=0.8):
    from svl_files import read
    channel = pick_channel(prepare(raw), channel)
    times = np.arange(tmin, tmax, 0.004)
    curves, skipped = {}, []
    for path in paths.split("\n"):
        name = path.replace("\\", "/").split("/")[-1]
        try:
            person = prepare(read(path))
            epochs = cut_epochs(person, event, tmin, tmax, (None, 0)).pick([channel])
        except Exception as error:
            skipped.append(f"{name} ({error})")
            continue
        for label in epochs.event_id:
            if len(epochs[label]):
                average = epochs[label].average()
                curve = np.interp(times, average.times, average.data[0] * 1e6)
                curves.setdefault(label, []).append((name, curve))
    if not curves:
        raise ValueError("None of the files could be used: " + "; ".join(skipped))

    fig, ax = plt.subplots(figsize=(10, 5))
    rows, text = [], []
    after = times > 0
    for label, people in curves.items():
        data = np.array([curve for _, curve in people])
        plot_average(ax, times, data, f"{label} ({len(people)} recordings)")
        mean = data.mean(axis=0)[after]
        top = int(np.abs(mean).argmax())
        text.append(f"{label}: average over {len(people)} recordings, peak {mean[top]:.1f} µV "
                    f"at {1000 * times[after][top]:.0f} ms.")
        for name, curve in people:
            top = int(np.abs(curve[after]).argmax())
            rows.append([label, name, curve[after][top], 1000 * times[after][top]])
    label_event_plot(ax, f"Grand average at {channel}, with standard error across recordings")
    if skipped:
        text.append("Left out: " + "; ".join(skipped) + ".")
    return finish(fig, " ".join(text), ["Event", "Recording", "Peak (µV)", "Peak time (ms)"], rows)


def time_frequency(raw, event="", channel=-1, tmin=-0.5, tmax=1.5):
    raw = prepare(raw)
    channel = pick_channel(raw, channel)
    pad = 0.5
    epochs = cut_epochs(raw, event, tmin - pad, tmax + pad, None).pick([channel])
    freqs = np.arange(4, min(40, raw.info["sfreq"] / 2 - 5) + 1.0)
    power, itc = epochs.compute_tfr("morlet", freqs, n_cycles=freqs / 2, return_itc=True, average=True)
    power.crop(tmin, tmax)
    itc.crop(tmin, tmax)
    compare = tmin < 0
    if compare:
        power.apply_baseline((None, 0), mode="logratio")
        change = 10 * power.data[0]
    else:
        change = 10 * np.log10(power.data[0] * 1e12)
    match = itc.data[0]

    fig, (left, right) = plt.subplots(1, 2, figsize=(13, 4.5))
    top = np.abs(change).max()
    unit = "dB from before the event" if compare else "dB"
    draw_map(left, power.times, freqs, change, "RdBu_r", (-top, top), unit)
    left.set_title(f"Power change (ERSP) at {channel}")
    draw_map(right, power.times, freqs, match, "viridis", (0, max(0.3, match.max())), "0 = random, 1 = identical")
    right.set_title(f"Timing consistency (ITC) at {channel}")

    after = power.times > 0
    text = f"{len(epochs)} trials. "
    if compare:
        late = change[:, after]
        f, t = np.unravel_index(np.abs(late).argmax(), late.shape)
        word = "more" if late[f, t] > 0 else "less"
        text += (f"Largest change: {word} {freqs[f]:.0f} Hz activity ({late[f, t]:+.1f} dB) "
                 f"{power.times[after][t]:.2f} s after the event. ")
    text += f"Trials line up best at {match.max():.2f} on a scale from 0 to 1."

    rows = []
    for band, (low, high) in BANDS.items():
        inside = (freqs >= low) & (freqs < high)
        if inside.any():
            rows.append([band, change[inside][:, after].mean(), match[inside][:, after].mean()])
    return finish(fig, text, ["Band", "Mean power (dB)", "Mean ITC"], rows)


def draw_map(ax, times, freqs, values, colors, limits, label):
    image = ax.pcolormesh(times, freqs, values, cmap=colors, vmin=limits[0], vmax=limits[1], shading="gouraud")
    ax.axvline(0, color="k", lw=0.8)
    ax.set(xlabel="Time from event (s)", ylabel="Frequency (Hz)")
    ax.figure.colorbar(image, ax=ax, label=label)


def coherence(data, sfreq, low, high, imaginary):
    size = int(2 * sfreq)
    count = data.shape[1] // size
    if count < 5:
        raise ValueError("Connectivity needs at least 10 seconds of data.")
    pieces = data[:, :count * size].reshape(len(data), count, size)
    pieces = (pieces - pieces.mean(axis=2, keepdims=True)) * np.hanning(size + 1)[:-1]
    freqs = np.fft.rfftfreq(size, 1 / sfreq)
    waves = np.fft.rfft(pieces, axis=2)[:, :, (freqs >= low) & (freqs < high)]
    cross = np.einsum("aef,bef->abf", waves, waves.conj())
    power = np.einsum("aaf->af", cross).real
    cross = cross / np.sqrt(power[:, None] * power[None] + 1e-20)
    values = np.abs(cross.imag) if imaginary else np.abs(cross) ** 2
    return values.mean(axis=2)


def connectivity(raw, band="Alpha", method="Coherence"):
    eeg = prepare(raw).pick("eeg")
    data = eeg.get_data() * 1e6
    sfreq = raw.info["sfreq"]
    low, high = BANDS[band]
    imaginary = method == "Imaginary coherence"
    if method == "Correlation":
        links = np.abs(np.corrcoef(mne.filter.filter_data(data, sfreq, low, high)))
    else:
        links = coherence(data, sfreq, low, high, imaginary)

    names = eeg.ch_names
    fig, ax = plt.subplots(figsize=(9, 8))
    image = ax.imshow(links, cmap="viridis", vmin=0, vmax=None if imaginary else 1)
    ax.set_xticks(range(len(names)), names, rotation=90, fontsize=6)
    ax.set_yticks(range(len(names)), names, fontsize=6)
    ax.set_title(f"{method}, {band} {low}-{high} Hz")
    fig.colorbar(image, shrink=0.8)

    strongest = np.argsort(np.triu(links, 1), axis=None)[::-1][:3]
    listed = []
    for place in strongest:
        a, b = np.unravel_index(place, links.shape)
        listed.append(f"{names[a]}-{names[b]} ({links[a, b]:.2f})")
    text = "Strongest links: " + ", ".join(listed) + ". "
    if imaginary:
        text += "This measure ignores links with no time delay, which are often the same source seen twice."
    else:
        text += ("Neighbouring electrodes often pick up the same source, so links between close pairs say little. "
                 "Imaginary coherence is stricter.")
    rows = [[ch, *links[i]] for i, ch in enumerate(names)]
    return finish(fig, text, ["", *names], rows)
