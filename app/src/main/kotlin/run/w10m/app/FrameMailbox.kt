package run.w10m.app

/** Holds only the newest frame and union of all damaged pixels until the next display tick.
 * A new frame buffer always requires a full refresh. No Android or native references here. */
internal class FrameMailbox<T : Any> {
    data class Damage(val left: Int, val top: Int, val right: Int, val bottom: Int) {
        val empty get() = left >= right || top >= bottom
        fun union(other: Damage) = if (empty) other else if (other.empty) this else
            Damage(minOf(left, other.left), minOf(top, other.top), maxOf(right, other.right), maxOf(bottom, other.bottom))
        fun clip(w: Int, h: Int) = Damage(left.coerceIn(0,w), top.coerceIn(0,h), right.coerceIn(0,w), bottom.coerceIn(0,h))
    }
    data class Update<T>(val frame: T, val damage: Damage)
    private var frame: T? = null
    private var pending: Damage? = null
    private var needsFull = false
    private var width = 0
    private var height = 0

    /** Recover from a failed swap without spinning while the surface is unavailable. */
    @Synchronized fun invalidate() {
        needsFull = true
    }
    @Synchronized fun offer(next: T, width: Int, height: Int, damage: Damage?): Boolean {
        val replaced = frame !== next
        val changed = if (needsFull || replaced || damage == null) Damage(0,0,width,height) else damage.clip(width,height)
        frame = next
        this.width = width
        this.height = height
        if (changed.empty) return false
        needsFull = false
        val idle = pending == null
        pending = if (damage == null || replaced) changed else pending?.union(changed) ?: changed
        return idle
    }
    @Synchronized fun take(): Update<T>? {
        val damage = pending ?: return null
        pending = null
        val result = if (needsFull) Damage(0,0,width,height) else damage
        needsFull = false
        return Update(checkNotNull(frame), result)
    }
}
