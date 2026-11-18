# Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| LED blinks amber; no sound from any input | no clocks: the DSP stalls a few seconds after each boot, and the watchdog reboots it | check the streamer is powered and running (its USB log or `/api/system/info`) and the four clock/data wires |
| Buzz on AUX ("brrr") even in silence, only while an AUX source is plugged in | ground loop: the ESP32 on a computer's USB plus a grounded AUX source | run the ESP32 from the speaker's 3.3 V (the normal setup); for bench work use a battery-powered AUX source |
| Left and right swapped on the digital input | word-clock polarity | already fixed in the streamer patch: WS output inverted, left = high |
| AUX much too loud, or too quiet | AUX gain | `NOCS_AUX_STEP` in `speaker-firmware/nocs.c`, then build and flash |
| No switch to the digital input | `NIRQ` wire, or a manual mode set with Setup | check the wire on GPIO 13; press Setup until both colours flash (automatic) |
| First fraction of a second of a stream missing | the switch from AUX takes about 0.25 s | expected |
| About 2 s from pause to silence from a Mac | AirPlay realtime streams | normal AirPlay behaviour; music apps on iOS use buffered streams and react faster |
| A `Nocs-Setup` Wi-Fi network appears | the streamer could not reach your Wi-Fi for a while and reopened its setup network, which has no password | it closes again once the home network is back |
| ESP32 resets under load (`reset_reason` `brownout` in `/api/system/info`) | 3.3 V rail sagging | not seen on our unit; feed the board from a separate 5 V regulator instead |

**Rules**
- **Never** USB and the speaker's 3.3 V on the ESP32 at the same time.
- Keep the speaker powered whenever the ESP32 is powered with its signal wires attached.
- Keep the old module unplugged: it would fight the ESP32 on the clock and data lines.

**Back to stock**
- `tools/venv/bin/python speaker-firmware/flash.py restore` restores the three pages from
  your backup.
- With the module refitted and the ESP32 removed, the speaker is then as it left the
  factory.
