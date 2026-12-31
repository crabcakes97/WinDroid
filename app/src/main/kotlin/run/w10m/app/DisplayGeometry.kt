package run.w10m.app

import kotlin.math.roundToInt

/** Shared host layout and input geometry, independent of device density. */
internal object DisplayGeometry {
    fun fit(w: Int, h: Int, guestW: Int, guestH: Int): Pair<Int, Int> {
        if (w <= 0 || h <= 0 || guestW <= 0 || guestH <= 0) return 0 to 0
        val scale = minOf(w.toDouble() / guestW, h.toDouble() / guestH)
        return (guestW * scale).roundToInt().coerceIn(1, w) to
            (guestH * scale).roundToInt().coerceIn(1, h)
    }

    /** Map coordinates relative to the fitted surface, not its letterbox or system bars. */
    fun pixel(value: Float, viewSize: Int, guestSize: Int): Int {
        if (viewSize <= 0 || guestSize <= 0 || !value.isFinite()) return 0
        return (value.toDouble() * guestSize / viewSize).toInt().coerceIn(0, guestSize - 1)
    }

    /** The guest uses an upright mode selected at boot. Rotation of the host does not recreate it. */
    fun safePortrait(w: Int, h: Int, left: Int, top: Int, right: Int, bottom: Int): Pair<Int, Int> {
        val safeW = w.toLong() - left.coerceAtLeast(0) - right.coerceAtLeast(0)
        val safeH = h.toLong() - top.coerceAtLeast(0) - bottom.coerceAtLeast(0)
        if (safeW <= 0 || safeH <= 0) return 1440 to 2560
        val short = minOf(safeW, safeH)
        val long = maxOf(safeW, safeH)
        // Uniform scale, within the guest's supported bounds; impossible aspect ratios use
        // the original 16:9 fallback. Each dimension is aligned to four pixels.
        val scale = minOf(1.0, 3840.0 / long).coerceAtLeast(640.0 / short)
        if (long * scale > 3840.0 + 1e-6) return 1440 to 2560
        return ((short * scale).roundToInt() and 3.inv()).coerceIn(640, 3840) to
            ((long * scale).roundToInt() and 3.inv()).coerceIn(640, 3840)
    }
}

/** At most one unsent MOVE in a consecutive run. A boundary preserves the previous run's
 * last event, before any down/up/cancel/key or other non-coalesced command. Caller synchronizes. */
internal class TouchMoves {
    class Entry(var text: String)
    private var last: Entry? = null
    fun offer(text: String): Entry? {
        last?.let { it.text = text; return null }
        return Entry(text).also { last = it }
    }
    fun boundary() { last = null }
    fun drain(entry: Entry): String {
        if (last === entry) last = null
        return entry.text
    }
}
