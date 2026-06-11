package com.personaphone.launcher

import android.view.GestureDetector
import android.view.MotionEvent

class SwipeListener(private val onSwipe: (Int) -> Unit) : GestureDetector.SimpleOnGestureListener() {
    override fun onFling(e1: MotionEvent?, e2: MotionEvent, vx: Float, vy: Float): Boolean {
        if (e1 == null) return false
        val dx = e2.x - e1.x
        if (Math.abs(dx) > 200 && Math.abs(vx) > 200) {
            onSwipe(if (dx > 0) -1 else 1); return true
        }
        return false
    }
}
