package run.w10m.app

fun main() {
    val m = FrameMailbox<Any>()
    val a = Any()
    val b = Any()
    val x = FrameMailbox.Damage(1,2,3,4)
    check(m.offer(a, 100, 200, x))
    check(m.take() == FrameMailbox.Update(a, FrameMailbox.Damage(0,0,100,200)))
    check(m.offer(a,100,200,x))
    repeat(1000) { check(!m.offer(a,100,200,FrameMailbox.Damage(5,6,9,10))) }
    check(m.take() == FrameMailbox.Update(a,FrameMailbox.Damage(1,2,9,10)))
    check(m.take() == null)
    check(!m.offer(a,100,200,FrameMailbox.Damage(-3,-4,-1,-2)))
    check(m.offer(a,100,200,x))
    check(!m.offer(b,30,40,x))
    check(m.take() == FrameMailbox.Update(b,FrameMailbox.Damage(0,0,30,40)))
    check(m.offer(b,30,40,FrameMailbox.Damage(-1,5,100,100)))
    check(m.take() == FrameMailbox.Update(b,FrameMailbox.Damage(0,5,30,40)))
    m.invalidate()
    check(m.offer(b,30,40,x))
    check(m.take() == FrameMailbox.Update(b,FrameMailbox.Damage(0,0,30,40)))
    check(m.offer(b,30,40,x))
    m.invalidate()
    check(m.take() == FrameMailbox.Update(b,FrameMailbox.Damage(0,0,30,40)))
    check(m.offer(b,30,40,x))
    check(m.take() == FrameMailbox.Update(b,x))
    println("Frame mailbox: 1,000 burst updates coalesced; new buffer, clipping and empty drain checked.")
}
