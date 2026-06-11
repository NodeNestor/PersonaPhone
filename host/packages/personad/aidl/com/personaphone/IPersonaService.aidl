package com.personaphone;

import com.personaphone.PersonaConfig;
import com.personaphone.PersonaStatus;
import com.personaphone.IPersonaObserver;

interface IPersonaService {
    /** Create a new persona from the given config. Returns the persona ID. */
    int  createPersona(in PersonaConfig config);

    /** Boot the persona (cold start; idempotent if already running). */
    void startPersona(int personaId);

    /** Suspend the persona — captures snapshot, stops the pVM. */
    void suspendPersona(int personaId);

    /** Resume from snapshot (hot or cold). */
    void resumePersona(int personaId);

    /** Delete the persona and zero its snapshot file. */
    void destroyPersona(int personaId);

    /** Atomic switch: previous foreground → background, target → foreground. */
    void switchToPersona(int personaId);

    PersonaStatus getStatus(int personaId);
    int[] listPersonas();

    /** Subscribe to lifecycle events. Returns observer ID for unregister. */
    int  registerObserver(in IPersonaObserver observer);
    void unregisterObserver(int observerId);
}
