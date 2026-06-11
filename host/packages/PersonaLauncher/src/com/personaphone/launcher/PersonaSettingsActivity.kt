package com.personaphone.launcher

import android.app.Activity
import android.os.Bundle
import android.os.ServiceManager
import android.widget.Button
import android.widget.TextView
import com.personaphone.IPersonaService

class PersonaSettingsActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_persona_settings)
        val svc = IPersonaService.Stub.asInterface(
            ServiceManager.getService("com.personaphone.IPersonaService/default"))
        val id = intent.getIntExtra("personaId", -1)
        val status = svc.getStatus(id)
        findViewById<TextView>(R.id.info).text = """
            Name:       ${status.name}
            ID:         ${status.personaId}
            State:      ${status.state}
            Snapshot:   ${status.snapshotPath}
        """.trimIndent()
        findViewById<Button>(R.id.suspend_button).setOnClickListener {
            Thread { svc.suspendPersona(id) }.start()
        }
        findViewById<Button>(R.id.destroy_button).setOnClickListener {
            Thread { svc.destroyPersona(id); finish() }.start()
        }
    }
}
