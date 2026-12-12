# A2 approved layout and driver contract
Upper octave black keys (left to right): REVERSE, ROLL, FILL, FREEZE, SNAPSHOT.
Lower octave black keys: PLAY/STOP, MUTE, REGEN, RESET, SHIFT.
Lower colored keys C D E F G A B = slices 1–7. Upper colored = 8–14. SHIFT + lower C/D = 15/16. Internal timing stays 16 steps.
Page buttons: SUSTAIN = Sample; FIX VEL = BF22; OCT+ = Delay; OCT− = Reverb. Press again to return ROOT. Fader soft takeover is per page. Root Amen/Break/Grimoire; Sample Sample/Pitch/Jump; BF22 Cutoff/Resonance/Drive; Delay Mix/Feedback/Time; Reverb Mix/Decay/Character.
Dedicated VOL+/VOL−: logarithmic master gain, 24 steps plus silence; smoothed, independent of page and snapshot. Hold-repeat belongs to the physical driver.
SNAPSHOT: first press stores current implemented musical params, pattern and RNG. Second recalls with a short 3 ms down/up gain ramp, preserving clock, transport, volume and mute. Not yet a complete snapshot of the future FX state. FX tail behavior not testable until actual DSP exists.
Input driver API: exs_black_key, exs_colored_key, exs_page_key, exs_fader, exs_volume. For thread safety, deliver events on audio-owner context through a queue; no direct GPIO/ADC access yet. LED state must be derived from this state, not inferred pin levels.
Existing A1 renderer supports only one embedded synthetic sample, not the original Ectocore engine/sample bank. BF22/delay/reverb/Grimoire parameters stored but not active DSP. Manual slices currently sound while transport runs.
Stock 1.0.9 binary contains key_scan, slider_scan and led_task strings at file offsets 0x3580,0x35a0,0x358c; literal references at 0x10b28,0x10bfc,0x10b94. These do not identify GPIO pins; disassembly and verification required before driving hardware. No opening/soldering required for this source-analysis step.
