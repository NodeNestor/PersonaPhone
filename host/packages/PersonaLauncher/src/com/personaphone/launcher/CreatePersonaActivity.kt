package com.personaphone.launcher

import android.app.Activity
import android.os.Bundle
import android.os.ServiceManager
import android.widget.Button
import android.widget.EditText
import android.widget.Spinner
import com.personaphone.IPersonaService
import com.personaphone.PersonaConfig

class CreatePersonaActivity : Activity() {

    private lateinit var personaService: IPersonaService

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_create_persona)
        personaService = IPersonaService.Stub.asInterface(
            ServiceManager.getService("com.personaphone.IPersonaService/default"))

        findViewById<Button>(R.id.create_button).setOnClickListener {
            val cfg = PersonaConfig().apply {
                name = findViewById<EditText>(R.id.name_input).text.toString()
                image = findViewById<Spinner>(R.id.image_spinner).selectedItem.toString()
                memBytes = 4L * 1024 * 1024 * 1024   // 4GB default
                vcpus = 4
                egressJson = """{"type":"raw"}"""
                encryptedSnapshot = true
                autoSuspendIdleMs = 5 * 60 * 1000L   // 5 minutes
                launcherSlot = -1
            }
            val id = personaService.createPersona(cfg)
            setResult(RESULT_OK, intent.putExtra("personaId", id))
            finish()
        }
    }
}
