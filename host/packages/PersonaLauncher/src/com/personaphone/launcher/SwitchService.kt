package com.personaphone.launcher

import android.app.Service
import android.content.Intent
import android.os.IBinder
import android.os.ServiceManager
import com.personaphone.IPersonaService

class SwitchService : Service() {
    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val target = intent?.getIntExtra("targetPersona", -1) ?: -1
        if (target >= 0) {
            Thread {
                IPersonaService.Stub.asInterface(
                    ServiceManager.getService("com.personaphone.IPersonaService/default"))
                    .switchToPersona(target)
            }.start()
        }
        return START_NOT_STICKY
    }
    override fun onBind(intent: Intent?): IBinder? = null
}
