## Station Desk 0.2.5

**Microphone input list.** The microphone list now shows every input on the selected audio device, not only the inputs already switched on in Audio device settings. An input that is off is marked "(off, choose to turn on)"; choosing it turns it on (audio restarts briefly). If the device has no inputs at all, the list says to choose an input device under Audio device…, and before Start audio it says to start audio first.

**Compressor controls are live.** Moving a compressor slider or the enable switch now changes the broadcast immediately; there is no Apply button. A Defaults button restores −12 dBFS, 2:1, 10 ms, 100 ms and 0 dB. Settings are still saved between launches. The defaults are deliberately gentle (about 0–2 dB of gain reduction on typical mastered music); for audible levelling start near −24 dBFS, 4:1, then raise makeup gain until the level is back up.

## Station Desk 0.2.4

A date at the start of a Journalism file name (`YYYY.MM.DD`) is now treated as that item's expiry date. The item stays in rotation through that date, in station time. When rotation next reaches it after that, it is moved to `Archive/YYYY/` beside the Journalism folder and skipped. Files are no longer archived just for having a date in their name, and scanning a folder archives nothing. Files without a leading date never expire.

Unexpired files that an earlier version moved to `Archive/` are not moved back automatically; return them to the Journalism folder to put them in rotation again.

## Station Desk 0.2.3

Rotation folders are now kept current while the station is running. Files added to a folder, including files synced from another computer through iCloud Drive, join the library within about a minute without relaunching or re-choosing the folder; removed files leave it. New files join the current shuffle cycle and appear as the hour-ahead queue refills. Rows already in the queue are not changed. A file is only read once its size has stopped changing, and a folder that is temporarily unavailable keeps its last known list. If rotation stopped because nothing was playable, it resumes when files arrive.

Reopening the app no longer regenerates the restored queue or restarts the shuffle cycles. The scheduled feed cleanup, which failed whenever it had history to remove, now works.

## Station Desk 0.2.2

Journalism scans now archive dated files through nested folders without changing how other subfolder audio is included in playback. Feed cleanup avoids overwriting a newer snapshot if publishing happens during a scheduled purge. The playback feed retains one hour of history.

## Station Desk 0.2.1

Journalism files beginning with a valid `YYYY.MM.DD` date are moved to `Archive/YYYY/` when the folder is scanned. The feed retains one hour of history and purges expired D1 history hourly, including when publishing stops.

Station Desk now prepares the next hour of local playback from the folder rotation settings. Music and inserts are already chosen in the visible list, using shuffled cycles. Next and natural track endings follow that list.

Drag upcoming tracks or use the arrow buttons to reorder them. Operator edits take precedence over generated rotation. Quarter-hour markers show the first time boundary falling within each track. Remote sessions hold the local queue; returning to local shifts its estimates.

The outbound website publisher records now-playing and the last hour actually played. Cloudflare feed activation requires a station account, database, and publisher key; see feed/README.md. Remote sessions are labeled with the selected DJ's name.

When a track has no embedded artist metadata, Station Desk uses its containing folder name as the artist in the queue and website feed.

The broadcast output now includes a stereo-linked soft-knee compressor after local, remote, ducking, and microphone mixing. Open **Compressor: ON** in the Microphone & Monitor section to adjust threshold, ratio, attack, release, and makeup gain, then click Apply. Defaults are −12 dBFS, 2:1, 10 ms, 100 ms, and 0 dB. Settings persist between launches; the final output clamp remains as a safety ceiling.

Download the universal DMG, open it, and drag Station Desk into Applications. Supports Apple silicon and Intel Macs running macOS 11+. This development build is ad hoc signed and is not Apple notarized; first launch may require Privacy & Security → Open Anyway.

Automated checks cover the scheduler, real decoder EOF-to-insertion path using a simulated device, routing, persistence, feed validation, and native window lifecycle. Five deliberate scheduler faults must be rejected by the revised behavioral tests. Physical broadcast-device routing and a live internet DJ session still require a listening check on the station hardware.
