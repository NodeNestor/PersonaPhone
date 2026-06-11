package com.personaphone.launcher

import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.os.IBinder
import android.os.ServiceManager
import android.util.Log
import android.view.GestureDetector
import android.view.MotionEvent
import android.widget.GridView
import androidx.recyclerview.widget.GridLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.personaphone.IPersonaObserver
import com.personaphone.IPersonaService
import com.personaphone.PersonaStatus

/**
 * Root host UI. Shows the persona picker grid; gestures switch between
 * personas. This is the *only* user-visible thing on the host — every "phone"
 * UX is inside the foreground pVM persona.
 */
class LauncherActivity : Activity() {

    private lateinit var personaService: IPersonaService
    private lateinit var recycler: RecyclerView
    private lateinit var adapter: PersonaAdapter
    private lateinit var gestures: GestureDetector
    private var observerId: Int = -1

    private val observer = object : IPersonaObserver.Stub() {
        override fun onStateChanged(status: PersonaStatus) {
            runOnUiThread { adapter.update(status) }
        }
        override fun onSwitchStarting(outgoing: Int, incoming: Int) {
            runOnUiThread { adapter.markSwitching(incoming) }
        }
        override fun onSwitchComplete(incoming: Int) {
            runOnUiThread { adapter.markActive(incoming) }
        }
        override fun onError(personaId: Int, message: String) {
            Log.e(TAG, "Persona $personaId error: $message")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_launcher)

        val binder: IBinder = ServiceManager.getService("com.personaphone.IPersonaService/default")
            ?: throw IllegalStateException("personad is not running")
        personaService = IPersonaService.Stub.asInterface(binder)

        recycler = findViewById(R.id.persona_grid)
        recycler.layoutManager = GridLayoutManager(this, 2)
        adapter = PersonaAdapter(onTap = ::switchTo, onLongPress = ::openSettings)
        recycler.adapter = adapter

        observerId = personaService.registerObserver(observer)
        refreshPersonas()

        gestures = GestureDetector(this, SwipeListener(::cyclePersona))
    }

    override fun onDestroy() {
        try { personaService.unregisterObserver(observerId) } catch (_: Exception) {}
        super.onDestroy()
    }

    override fun dispatchTouchEvent(ev: MotionEvent): Boolean {
        gestures.onTouchEvent(ev)
        return super.dispatchTouchEvent(ev)
    }

    private fun refreshPersonas() {
        val ids = personaService.listPersonas()
        val list = ids.map { personaService.getStatus(it) }
        adapter.replace(list)
    }

    private fun switchTo(personaId: Int) {
        Thread { personaService.switchToPersona(personaId) }.start()
    }

    private fun cyclePersona(direction: Int) {
        val ids = personaService.listPersonas().toList()
        if (ids.isEmpty()) return
        val fg = ids.indexOfFirst { personaService.getStatus(it).isForeground }
        val next = ids[((fg + direction + ids.size) % ids.size)]
        switchTo(next)
    }

    private fun openSettings(personaId: Int) {
        startActivity(Intent(this, PersonaSettingsActivity::class.java)
            .putExtra("personaId", personaId))
    }

    companion object { private const val TAG = "PersonaLauncher" }
}
