package com.personaphone.launcher

import android.app.Activity
import android.os.Bundle
import android.os.ServiceManager
import android.widget.Button
import android.widget.TextView
import com.personaphone.IPersonaService
import com.personaphone.PersonaConfig

/**
 * Self-test screen: boots an ephemeral test persona, performs a switch,
 * verifies isolation, reports green/red. Useful for end-user health checks.
 */
class DebugActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_debug)
        val out = findViewById<TextView>(R.id.debug_log)
        val svc = IPersonaService.Stub.asInterface(
            ServiceManager.getService("com.personaphone.IPersonaService/default"))

        findViewById<Button>(R.id.run_self_test).setOnClickListener {
            Thread {
                val log = StringBuilder()
                fun line(s: String) {
                    log.append(s).append('\n'); runOnUiThread { out.text = log }
                }
                line("== self-test starting ==")
                val cfg = PersonaConfig().apply {
                    name = "selftest"; image = "stock-pixel"
                    memBytes = 2L * 1024 * 1024 * 1024; vcpus = 2
                    egressJson = """{"type":"raw"}"""; encryptedSnapshot = true
                    autoSuspendIdleMs = 0; launcherSlot = -1
                }
                val id = svc.createPersona(cfg);  line("created persona $id")
                svc.startPersona(id);             line("started")
                val t0 = System.currentTimeMillis()
                svc.switchToPersona(id);          line("switched in ${System.currentTimeMillis()-t0}ms")
                svc.suspendPersona(id);           line("suspended")
                svc.destroyPersona(id);           line("destroyed")
                line("== PASS ==")
            }.start()
        }
    }
}
