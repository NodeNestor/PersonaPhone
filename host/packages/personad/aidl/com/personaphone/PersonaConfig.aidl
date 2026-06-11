package com.personaphone;

@JavaDerive(toString=true, equals=true)
parcelable PersonaConfig {
    /** Human-readable name shown in launcher. */
    String name;
    /** Persona image variant (e.g. "grapheneos", "stock-pixel", "burner"). */
    String image;
    /** Bytes of RAM for the pVM. */
    long memBytes;
    /** vCPU count. */
    int vcpus;
    /** Egress configuration as a JSON object (parsed by netnsd). */
    String egressJson;
    /** Whether snapshots should be encrypted with Trusty-sealed AEAD. */
    boolean encryptedSnapshot;
    /** Whether the persona should auto-suspend when not foreground for this many ms. */
    long autoSuspendIdleMs;
    /** Optional fixed slot index in the launcher grid (-1 = next free). */
    int launcherSlot;
}
