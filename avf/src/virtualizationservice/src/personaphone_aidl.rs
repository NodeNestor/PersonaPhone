//! Implementation of the PersonaPhone suspend/resume AIDL extensions.
//!
//! The AOSP `VirtualizationService` exposes `IVirtualMachine.suspend()` and
//! `resume()` (added by our patch series). The actual snapshot
//! capture/restore is delegated to crosvm via `personaphone::snapshot`.

use crate::aidl::VirtualMachine;
use anyhow::{Context, Result};
use binder::ParcelFileDescriptor;
use std::fs::File;
use std::os::fd::{FromRawFd, IntoRawFd};
use std::time::Instant;

pub struct SuspendOptions {
    pub snapshot_fd: ParcelFileDescriptor,
    pub compressed:  bool,
    pub encrypted:   bool,
    pub encryption_key_handle: i32,
}
pub struct ResumeOptions {
    pub snapshot_fd: ParcelFileDescriptor,
    pub encryption_key_handle: i32,
}

impl VirtualMachine {
    pub fn suspend(&self, opts: SuspendOptions) -> Result<()> {
        let t0 = Instant::now();
        // Stream crosvm's Suspendable trait outputs into the fd.
        let fd = opts.snapshot_fd.as_ref().as_raw_fd();
        let mut writer = unsafe { File::from_raw_fd(libc::dup(fd)) };
        self.crosvm()
            .snapshot(&mut writer, opts.compressed, opts.encrypted, opts.encryption_key_handle)
            .with_context(|| "crosvm snapshot")?;
        log::info!("VM {} suspended in {:?}", self.id(), t0.elapsed());
        Ok(())
    }

    pub fn resume(&self, opts: ResumeOptions) -> Result<()> {
        let t0 = Instant::now();
        let fd = opts.snapshot_fd.as_ref().as_raw_fd();
        let mut reader = unsafe { File::from_raw_fd(libc::dup(fd)) };
        self.crosvm()
            .restore(&mut reader, opts.encryption_key_handle)
            .with_context(|| "crosvm restore")?;
        log::info!("VM {} resumed in {:?}", self.id(), t0.elapsed());
        Ok(())
    }
}
