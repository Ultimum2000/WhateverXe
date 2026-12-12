#!/usr/bin/env python3
"""Read a small allowlist of counters locally. No upload or persistent sampling."""
import re, struct, subprocess, sys, time
def run(*args):
    return subprocess.check_output(args).decode(errors='replace')
def report(raw):
    def blob(key):
        item=re.search('"'+key+'" = <([0-9a-fA-F]+)>',raw)
        return bytes.fromhex(item[1]) if item else b''
    data=blob('TGLNoPOSHLive')
    if '"TGLNoPOSHReady" = Yes' not in raw or len(data)!=44:
        sys.exit('Inactive. Check the driver, loaded kext and exactly one test flag.')
    v=struct.unpack('<11I',data)
    if v[0]!=2 or v[1]>1: sys.exit('Unexpected counter schema')
    print('TGL-Test-01', 'B suppression' if v[1] else 'A control')
    for name,val in zip('calls cleared declined initSanitized resetOrOtherSanitized lrcaZeroed controlCleared layoutMismatch requested'.split(),v[2:]):
        print(name,val)
    head=blob('WhateverXeHangSnapsHead')
    if len(head)>=32 and struct.unpack_from('<Q',head)[0]==6:
        print('recorderResets',struct.unpack_from('<Q',head,24)[0])
    else: print('recorderResets unavailable')
    if v[9] or (not v[1] and v[3]): sys.exit('Unexpected counters. Stop trial and restore previous setup.')
    if not v[10]: print('No flagged requests yet. Repeat after normal use.')
    if v[1] and (not v[3] or not sum(v[5:7])): print('Suppression effect unconfirmed.')
if __name__=='__main__':
    print(time.strftime('%Y-%m-%d %H:%M:%S %z'),run('sw_vers','-buildVersion').strip())
    report(run('ioreg','-lw0','-d','1'))
