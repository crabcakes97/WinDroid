package run.w10m.app

/** Distinguish guest notification frequency from successful host buffer submissions.
 * Neither count is physical panel FPS, and quiet scenes are deliberately not drawn. */
internal class FramePerformance {
    data class Sample(val updates: Double, val submitted: Double, val meanUploadMs: Double,
                      val worstDrawMs: Double, val failures: Int)
    private var since = 0L
    private var updates = 0
    private var submitted = 0
    private var uploadMicros = 0L
    private var worstNs = 0L
    private var failures = 0

    @Synchronized fun reset(now: Long) {
        since = now; updates = 0; submitted = 0; uploadMicros = 0; worstNs = 0; failures = 0
    }
    @Synchronized fun updated() { updates++ }
    @Synchronized fun drawn(uploadUs: Int, elapsedNs: Long) {
        if (uploadUs < 0) { failures++; return }
        submitted++
        uploadMicros += uploadUs
        worstNs = maxOf(worstNs, elapsedNs)
    }
    @Synchronized fun sample(now: Long): Sample {
        val span = (now - since).coerceAtLeast(1L)
        val result = Sample(updates * 1e9 / span, submitted * 1e9 / span,
            if (submitted == 0) 0.0 else uploadMicros / 1000.0 / submitted,
            worstNs / 1e6, failures)
        reset(now)
        return result
    }
}
