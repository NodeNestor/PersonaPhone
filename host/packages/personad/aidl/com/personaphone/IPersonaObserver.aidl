package com.personaphone;
import com.personaphone.PersonaStatus;

oneway interface IPersonaObserver {
    void onStateChanged(in PersonaStatus status);
    void onSwitchStarting(int outgoing, int incoming);
    void onSwitchComplete(int incoming);
    void onError(int personaId, String message);
}
