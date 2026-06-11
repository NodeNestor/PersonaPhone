package com.personaphone;

@JavaDerive(toString=true, equals=true)
parcelable PersonaStatus {
    int  personaId;
    String name;
    /** One of CREATED, BOOTING, ACTIVE, SNAPSHOTTING, SUSPENDED_HOT,
        SUSPENDED_COLD, DESTROYED, CRASHED. */
    String state;
    boolean isForeground;
    long lastTransitionTimestampMs;
    long memUsedBytes;
    long snapshotBytes;
    String snapshotPath;
}
