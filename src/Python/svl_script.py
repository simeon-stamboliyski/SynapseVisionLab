import contextlib
import io
import traceback

import matplotlib.pyplot as plt
import mne
import numpy as np

from svl_helpers import finish


def run_script(raw, code):
    names = {"raw": raw.copy(), "mne": mne, "np": np, "plt": plt}
    printed = io.StringIO()
    try:
        with contextlib.redirect_stdout(printed):
            exec(compile(code, "script", "exec"), names)
    except Exception as error:
        frames = traceback.extract_tb(error.__traceback__)
        lines = [frame.lineno for frame in frames if frame.filename == "script"]
        line = getattr(error, "lineno", None) or (lines[-1] if lines else "?")
        raise RuntimeError(f"Line {line}: {type(error).__name__}: {error}") from error

    text = printed.getvalue().strip() or "Finished."
    answer = finish(plt.gcf(), text) if plt.get_fignums() else {"text": text}
    result = names["raw"]
    if not isinstance(result, mne.io.BaseRaw):
        raise RuntimeError("The variable raw must stay an MNE recording.")
    if not same(raw, result):
        answer["raw"] = result
    return answer


def same(a, b):
    return (a.ch_names == b.ch_names and a.info["sfreq"] == b.info["sfreq"] and a.n_times == b.n_times
            and np.array_equal(a.get_data(), b.get_data())
            and list(a.annotations.onset) == list(b.annotations.onset)
            and list(a.annotations.description) == list(b.annotations.description))
