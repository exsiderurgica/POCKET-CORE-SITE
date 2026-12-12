#!/usr/bin/env python3
"""Patch the pinned UAC descriptor, retaining the already tested audio interfaces."""
import pathlib,re
root=pathlib.Path('managed_components/espressif__usb_device_uac')
d=root/'tusb/usb_descriptors.c';c=root/'tusb/tusb_config.h'
s=d.read_text()
s,n=re.subn(r'(#define\s+CONFIG_TOTAL_LEN\s+\([^\n]*)(\))',r'\1 + TUD_MIDI_DESC_LEN\2',s,count=1);assert n==1,'UAC descriptor total length not found'
s,n=re.subn(r'(TUD_CONFIG_DESCRIPTOR\(\s*1\s*,\s*)ITF_NUM_TOTAL\b',r'\1(ITF_NUM_TOTAL + 2)',s,count=1);assert n==1,'UAC interface count not found'
s,n=re.subn(r'(TUD_AUDIO_DESCRIPTOR\([^\n]*\),\s*\n)',r'\1    TUD_MIDI_DESCRIPTOR(ITF_NUM_TOTAL, 0, 0x03, 0x83, 64),\n',s,count=1);assert n==1,'UAC audio descriptor not found'
d.write_text(s)
s=c.read_text()
end=s.rfind('#endif');assert end>=0
s=s[:end]+'''\n#undef CFG_TUD_MIDI
#define CFG_TUD_MIDI 1
#undef CFG_TUD_MIDI_RX_BUFSIZE
#define CFG_TUD_MIDI_RX_BUFSIZE 128
#undef CFG_TUD_MIDI_TX_BUFSIZE
#define CFG_TUD_MIDI_TX_BUFSIZE 128
'''+s[end:]
c.write_text(s)
print('UAC+MIDI composite descriptor patched, audio unchanged')
