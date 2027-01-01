package run.w10m.app
fun main() {
    val p = FramePerformance()
    p.reset(100)
    repeat(120) { p.updated() }
    repeat(60) { p.drawn(1000, 3_000_000) }
    p.drawn(-1, 10_000_000)
    val s = p.sample(1_000_000_100)
    check(s.updates == 120.0 && s.submitted == 60.0 && s.meanUploadMs == 1.0 && s.worstDrawMs == 3.0 && s.failures == 1)
    val idle = p.sample(2_000_000_100)
    check(idle.updates == 0.0 && idle.submitted == 0.0 && idle.meanUploadMs == 0.0 && idle.failures == 0)
    p.updated(); p.drawn(2500, 50_000_000)
    val later = p.sample(4_000_000_100)
    check(later.updates == 0.5 && later.submitted == 0.5 && later.meanUploadMs == 2.5 && later.worstDrawMs == 50.0)
    println("Frame performance: notification/submission separation, upload time, worst draw, idle and reset passed.")
}
