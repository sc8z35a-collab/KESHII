import numpy as np


def pitch(x, sr):
    """The middle of the voice in Hz, 0 when there is none."""
    k = max(1, round(sr / 11025)); a = x[:len(x) // k * k].reshape(-1, k).mean(1); sr = sr / k; n, h, out = int(sr * .05), int(sr * .02), []
    if len(a) < n: return 0
    top = np.sqrt((a ** 2).mean()); lo, hi = int(sr / 500), int(sr / 60); win = np.hanning(n); w = np.fft.irfft(abs(np.fft.rfft(win, 2 * n)) ** 2)[:n]; w = w / w[0] + .05
    y = np.lib.stride_tricks.sliding_window_view(a, n)[::h]; y = y - y.mean(1, keepdims=True); y = y[np.sqrt((y ** 2).mean(1)) >= top * .5]
    if not len(y): return 0
    r = np.fft.irfft(abs(np.fft.rfft(y * win, 2 * n)) ** 2)[:, :n]; r = r / (r[:, :1] + 1e-9) / w; q = r[:, lo:min(hi, n - 1)]; m = q.max(1)
    for q, m in zip(q[m >= .45], m[m >= .45]):
        j = int(np.argmax(q > m * .88))
        while j + 1 < len(q) and q[j + 1] > q[j]: j += 1
        out.append(sr / (lo + j))
    return float(np.median(out)) if len(out) > 2 else 0
