package android.system.virtualizationservice;

@JavaDerive(toString=true, equals=true)
parcelable ResumeOptions {
    /** Source file descriptor. crosvm reads the snapshot from here. */
    ParcelFileDescriptor snapshotFd;
    /** Optional Trusty key handle for unsealing. -1 = auto. */
    int encryptionKeyHandle;
}
