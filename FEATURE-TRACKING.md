# Station Desk and website feature tracking

This document tracks decisions and implementation status for Station Desk and the Radio Saint Johns website. Completed means the change is shipped; any remaining operational check is called out separately.

## A. Improve the listening experience

### Ready to work on

- [x] **Expire dated Journalism files.** A filename in the Journalism folder that starts with a valid `YYYY.MM.DD` date carries its expiry date. The file airs through that date; when rotation next selects it afterwards it moves to `Archive/YYYY/` outside the active Journalism folder and is skipped. The original audio and filename are kept; nothing is deleted. Implemented in Station Desk 0.2.4, replacing the 0.2.1 behavior that archived every dated file when the folder was scanned.
- [x] **Add output compression/mastering.** Shipped in Station Desk 0.2.0 build 9. A stereo-linked soft-knee compressor processes the complete broadcast mix, including the microphone, with persistent controls and documented defaults. Since 0.2.5 the controls act live while they move (no Apply step) and have a Defaults button; on test signals the 2:1 / −12 dBFS defaults give only about 0–2 dB of gain reduction, so they may be too gentle. **Still needed:** listen on the station setup and adjust the defaults if needed. Folder-specific processing settings are a future feature and are out of scope for this pass.
- [x] **List every microphone input.** Station Desk 0.2.5 lists all inputs of the audio device in the microphone menu, turns an inactive input on when it is chosen, and explains an empty list (no input device, or audio not started). Earlier versions listed only inputs already switched on, so the menu could be empty.
- [x] **Fill missing artist metadata from the containing folder.** Shipped in Station Desk 0.2.0 build 6. Embedded artist metadata is preserved; the parent folder name is used when it is missing.
- [x] **Purge expired published updates.** Now-playing expires publicly after 90 seconds without updates. History is filtered to one hour and a scheduled worker purge removes expired rows from D1 even when the broadcaster stops sending updates.

- [x] **Pick up new files while running.** Implemented in Station Desk 0.2.3 (not yet built or released). Rotation folders are rechecked about every 30 seconds in the background, so files synced from another computer through iCloud Drive join the library without a relaunch. **Still needed:** build, run the native test suite, and confirm on the broadcast Mac with a real iCloud folder.

### Not ready to work on

- [ ] **Music genre folders and scheduling rules.** Sort music into genre folders and add scheduling or playback parameters by genre. This needs a separate scoping pass after the library has been reviewed and the genres are known. Do not design the taxonomy or scheduling rules yet.

## B. Make the static website more useful

### Ready to work on

- [x] **Show now playing and the last hour of history.** Shipped on the static site. The page shows current playback and filters actual history to the previous hour; upcoming queue choices remain private. Feed storage is purged to one hour as well; see the purge item above.
- [x] **Link the message group.** The static site links to the KRSJ Google Group at `https://groups.google.com/g/krsj`. The `/members` URL was rejected because it opened a member-list view.

## Completion checks

- Journalism files stay in rotation through the date in their filename and are archived, recoverable, the next time rotation selects them after it; other filenames are unaffected.
- The Journalism archive move preserves original audio and filenames and affects only files with valid `YYYY.MM.DD` prefixes whose date has passed.
- The compressor is enabled on the broadcast mix and passes an on-air listening check for level consistency and artifacts.
- Expired history is removed from persistent feed storage and public responses, including after publishing stops; public retention is one hour.
- The site continues to display current playback and only history from the previous hour.
- The Google Group join link opens the group's join flow with the intended membership settings.

## Related implementation notes

- Current feed retention and stale-state behavior are described in [`feed/README.md`](feed/README.md) and [`station-desk/SPEC.md`](station-desk/SPEC.md).
- The website playback display is in [`index.html`](index.html) and [`now-playing.js`](now-playing.js).
