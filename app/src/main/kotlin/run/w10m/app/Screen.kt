package run.w10m.app

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.PixelFormat
import android.graphics.Rect
import android.os.Handler
import android.os.HandlerThread
import android.os.Process
import android.util.Log
import android.view.Choreographer
import android.view.MotionEvent
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import java.nio.ByteBuffer
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

/** Shows the kernel's screen and gives it the touches. */
class Screen(context: Context) : SurfaceView(context), SurfaceHolder.Callback {
    /** Whether the view is there to be drawn on. */
    var onSeen: (Boolean) -> Unit = {}
    var onTouch: (ms: Long, fingers: List<String>, moveOnly: Boolean) -> Unit = { _, _, _ -> }
    private val activeFingers = linkedMapOf<Int, Pair<Int, Int>>()
    /** Upward pull at the foot of the guest screen, retained from .8.0. */
    var onPull: (Float) -> Unit = {}
    private var began = 0f

    private val thread = HandlerThread("screen", Process.THREAD_PRIORITY_DISPLAY).apply { start() }
    private val handler = Handler(thread.looper)
    /** The surface as `Native` knows it, 0 without one. Owned by `handler` thread for EGL thread affinity. */
    private var window = 0L
    @Volatile private var frame: Frame? = null
    @Volatile private var targetWidth = Session.WIDTH
    @Volatile private var targetHeight = Session.HEIGHT
    @Volatile private var pendingWidth = Session.WIDTH
    @Volatile private var pendingHeight = Session.HEIGHT
    private val mailbox = FrameMailbox<Frame>()
    // Schedule at most one render callback per display tick on the existing EGL thread.
    private val renderTick = Choreographer.FrameCallback { draw() }
    private fun scheduleDraw() { handler.post { Choreographer.getInstance().postFrameCallback(renderTick) } }
    private val stats = Stats()
    internal val performance = FramePerformance()
    @Volatile var measurePerformance = false

    init {
        // Keep the backing surface at the active resolution so view resizes while the picture is still do not blur it.
        holder.setFixedSize(targetWidth, targetHeight)
        holder.setFormat(PixelFormat.RGBX_8888)
        holder.addCallback(this)
        isFocusable = true
        defaultFocusHighlightEnabled = false // Android would lay it over all of Windows for who has a keyboard
    }

    /** Updates the backing surface and aspect ratio for the active Windows resolution. */
    fun setResolution(w: Int, h: Int) {
        if (w <= 0 || h <= 0) return
        pendingWidth = w
        pendingHeight = h
        if (w == targetWidth && h == targetHeight) return
        cancelFingers()
        targetWidth = w
        targetHeight = h
        holder.setFixedSize(w, h)
        requestLayout()
    }

    /** The frame is new, or this part of it has changed. From any thread; changes that come faster than the display are drawn once. */
    fun show(f: Frame, part: Rect? = null) {
        frame = f
        if (measurePerformance) performance.updated()
        if (f.width != pendingWidth || f.height != pendingHeight) {
            pendingWidth = f.width
            pendingHeight = f.height
            post { setResolution(f.width, f.height) }
        }
        val damage = part?.let { FrameMailbox.Damage(it.left, it.top, it.right, it.bottom) }
        if (mailbox.offer(f, f.width, f.height, damage)) scheduleDraw()
    }

    /** As large as the parent allows in the shape of the phone's screen. */
    override fun onMeasure(widthSpec: Int, heightSpec: Int) {
        val (w, h) = MeasureSpec.getSize(widthSpec) to MeasureSpec.getSize(heightSpec)
        val (fitW, fitH) = DisplayGeometry.fit(w, h, targetWidth, targetHeight)
        setMeasuredDimension(fitW, fitH)
    }

    private fun draw() {
        val update = mailbox.take() ?: return
        val part = update.damage
        val f = update.frame
        if (window == 0L) { mailbox.invalidate(); return }
        val began = System.nanoTime()
        val copying = Native.draw(window, f.memory, f.stride, f.width, f.height, part.left, part.top, part.right, part.bottom)
        val elapsed = System.nanoTime() - began
        if (copying >= 0) stats.add(copying, elapsed)
        else mailbox.invalidate()
        if (measurePerformance) performance.drawn(copying, elapsed)
    }

    override fun surfaceCreated(h: SurfaceHolder) {
        val surface = h.surface
        val done = CountDownLatch(1)
        handler.post {
            if (window != 0L) Native.close(window)
            window = Native.open(surface)
            mailbox.invalidate()
            done.countDown()
        }
        done.await(2, TimeUnit.SECONDS)
    }

    override fun surfaceChanged(h: SurfaceHolder, format: Int, width: Int, height: Int) {
        onSeen(true)
        frame?.let(::show)
    }

    override fun surfaceDestroyed(h: SurfaceHolder) {
        cancelFingers()
        val done = CountDownLatch(1)
        handler.post {
            if (window != 0L) Native.close(window)
            window = 0L
            done.countDown()
        }
        done.await(2, TimeUnit.SECONDS)
        onSeen(false)
    }

    /** Every finger that is down is named each time, with what has become of it; Windows takes ten. */
    @SuppressLint("ClickableViewAccessibility")
    override fun onTouchEvent(e: MotionEvent): Boolean {
        val f = frame ?: return true
        if (width <= 0 || height <= 0 || isLayoutRequested || f.width != targetWidth || f.height != targetHeight) {
            cancelFingers()
            return true
        }
        if (e.actionMasked == MotionEvent.ACTION_DOWN) cancelFingers()
        else if (activeFingers.isEmpty()) return true
        val changed = when (e.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> 'd'
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> 'u'
            MotionEvent.ACTION_MOVE -> 'm'
            MotionEvent.ACTION_CANCEL -> 'c'
            else -> return true
        }
        if (e.actionMasked == MotionEvent.ACTION_DOWN) began = e.y
        if (changed == 'm' && began - e.y > height / 80f) onPull((height - began) / width)
        val fingers = (0 until minOf(e.pointerCount, 10)).mapNotNull { i ->
            val id = e.getPointerId(i)
            val state = if (changed == 'c' || i == e.actionIndex) changed else 'm'
            if (state != 'd' && id !in activeFingers) return@mapNotNull null
            val x = DisplayGeometry.pixel(e.getX(i), width, f.width)
            val y = DisplayGeometry.pixel(e.getY(i), height, f.height)
            if (state == 'u' || state == 'c') activeFingers.remove(id)
            else activeFingers[id] = x to y
            "$id $state $x $y"
        }
        if (fingers.isNotEmpty()) onTouch(e.eventTime, fingers, changed == 'm')
        if (changed == 'c') cancelFingers()
        return true
    }

    /** A rotated or resized surface invalidates a gesture's old coordinate space. */
    fun cancelFingers() {
        if (activeFingers.isEmpty()) return
        val cancel = activeFingers.map { (id, pos) -> "$id c ${pos.first} ${pos.second}" }
        activeFingers.clear()
        onTouch(android.os.SystemClock.uptimeMillis(), cancel, false)
    }

    override fun onSizeChanged(w: Int, h: Int, oldW: Int, oldH: Int) {
        super.onSizeChanged(w, h, oldW, oldH)
        if (w != oldW || h != oldH) cancelFingers()
    }

    fun release() {
        handler.post { Choreographer.getInstance().removeFrameCallback(renderTick) }
        thread.quitSafely()
    }
}

/** crates/w10m-screen */
internal object Native {
    init {
        System.loadLibrary("w10mscreen")
    }

    /** 0 if the surface is gone. */
    @JvmStatic external fun open(surface: Surface): Long

    @JvmStatic external fun close(window: Long)

    /** Shows a part of the picture. Gives the microseconds that uploading/copying took, or less than 0 if the window is not there. */
    @JvmStatic external fun draw(window: Long, picture: ByteBuffer, stride: Int, width: Int, height: Int, left: Int, top: Int, right: Int, bottom: Int): Int
}

/** What drawing costs, in the log every two seconds: `adb shell setprop log.tag.W10M.frames DEBUG`. */
private class Stats {
    private var since = System.nanoTime()
    private var copying = 0L // microseconds
    private var longest = 0
    private var all = 0L
    private var count = 0

    fun add(us: Int, ns: Long) {
        count++
        copying += us
        longest = maxOf(longest, us)
        all += ns
        val now = System.nanoTime()
        if (now - since < 2_000_000_000) return
        if (Log.isLoggable(TAG, Log.DEBUG)) {
            Log.d(TAG, "%.1f frames a second; copying %.2f ms each, %.2f at most; with waiting for a buffer %.2f".format(count * 1e9 / (now - since), copying / 1e3 / count, longest / 1e3, all / 1e6 / count))
        }
        since = now
        copying = 0
        longest = 0
        all = 0
        count = 0
    }

    private companion object {
        const val TAG = "W10M.frames"
    }
}
