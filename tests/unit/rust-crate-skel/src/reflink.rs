//! FICLONE / copy_file_range-based fast snapshot writes.
//!
//! When the underlying filesystem supports reflinks (f2fs `compress_chksum`,
//! btrfs, XFS reflinks), we can clone the previous snapshot file with O(1)
//! cost and only write the dirty pages. This is the trick from
//! `cocoonstack/cocoon` for fast container restore.

#[cfg(target_os = "linux")]
use std::os::fd::AsRawFd;
use std::fs::File;
use std::io::Result;

#[cfg(target_os = "linux")]
const FICLONE: u64 = 0x4020_9409;  // From <linux/fs.h>, glibc doesn't expose

/// Try to copy `src` to `dst` using FICLONE. Returns Ok(true) if successful,
/// Ok(false) if the FS doesn't support reflink (caller should fall back to a
/// regular copy), Err on hard error.
#[cfg(target_os = "linux")]
pub fn try_reflink(src: &File, dst: &File) -> Result<bool> {
    use std::io;
    let r = unsafe { libc::ioctl(dst.as_raw_fd(), FICLONE as _, src.as_raw_fd()) };
    if r == 0 { Ok(true) }
    else {
        let e = io::Error::last_os_error();
        if e.raw_os_error() == Some(libc::EOPNOTSUPP) || e.raw_os_error() == Some(libc::EXDEV) {
            Ok(false)
        } else { Err(e) }
    }
}

#[cfg(not(target_os = "linux"))]
pub fn try_reflink(_src: &File, _dst: &File) -> Result<bool> { Ok(false) }
