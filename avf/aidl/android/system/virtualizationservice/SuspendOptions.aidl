package android.system.virtualizationservice;

@JavaDerive(toString=true, equals=true)
parcelable SuspendOptions {
    /** Where to write the snapshot file. crosvm streams to this fd. */
    ParcelFileDescriptor snapshotFd;
    /** zstd-L1 compression. */
    boolean compressed;
    /** Wrap the writer in KeystoreSealedFile (Trusty-sealed AEAD). */
    boolean encrypted;
    /** Optional Trusty key handle. -1 = auto-derive from VM's DICE. */
    int encryptionKeyHandle;
}
