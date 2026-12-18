#!/usr/bin/env python3
"""Print selected WEXGTClock schema 3 fields once. No files or network."""
import re
import struct
import subprocess

def report(raw):
    match = re.search(r'"WEXGTClock"\s*=\s*<([a-fA-F0-9]+)>', raw)
    if not match or len(match[1]) != 68 * 16:
        raise SystemExit('WEXGTClock missing or wrong size. Check build and boot arguments.')
    q = struct.unpack('<68Q', bytes.fromhex(match[1]))
    if q[0] != 3:
        raise SystemExit('Unsupported clock schema')
    flags = q[1]
    mode = flags & 7
    print(f'wexgt={mode} flags={flags:#x} samples={q[3]} resetsSeen={q[44]} wakesSeen={q[45]}')
    if mode not in (1, 2, 3, 4) or flags & (32 | 64 | 256):
        raise SystemExit('Unexpected mode, initialization failure or missing hook')
    if mode & 1:
        if not flags & 16:
            raise SystemExit('Scaling has not initialized. Recheck after ordinary desktop activity.')
        print(f'Governor request {q[24]} MHz, ups={q[28]} downs={q[29]} parks={q[30]}')
    if mode & 2:
        print(f'Media gating writes={q[49]} readbackOK={q[50]} skipReason={q[52]}')
        if not q[50]:
            raise SystemExit('Media gating unconfirmed')
    code = (q[8] >> 11) & 511
    print(f'RPSTAT1 sample {code*50/3:.1f} MHz' if code and q[8]!=0xffffffff else 'No usable frequency sample')

if __name__ == '__main__':
    report(subprocess.check_output(['/usr/sbin/ioreg','-lw0','-d','1'], text=True, errors='replace'))
