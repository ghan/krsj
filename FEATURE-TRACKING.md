# Station Desk and website feature tracking

This document tracks decisions and implementation status for Station Desk and the Radio Saint Johns website. Completed means the change is shipped; any remaining operational check is called out separately.

## A. Improve the listening experience

### Ready to work on

- [x] **Expire dated Journalism files.** Station Desk 0.2.5 keeps valid leading `YYYY.MM.DD` dates inclusive in station time. The background watcher archives expired audio to a sibling `Archive/YYYY/` even if the rule is disabled. Queued and restored expired files are skipped. A conflict keeps both files intact and shows a warning.
- [x] **Add output compression/mastering.** Shipped in Station Desk 0.2.0 build 9. A stereo-linked soft-knee compressor processes the complete broadcast mix, including the microphone, with persistent controls and documented defaults. **Still needed:** listen on the station setup and adjust the defaults if needed. Folder-specific processing settings are a future feature and are out of scope for this pass.
- [x] **Fill missing artist metadata from the containing folder.** Shipped in Station Desk 0.2.0 build 6. Embedded artist metadata is preserved; the parent folder name is used when it is missing.
- [x] **Purge expired published updates.** Now-playing expires publicly after 90 seconds without updates. History is filtered to one hour and a scheduled worker purge removes expired rows from D1 even when the broadcaster stops sending updates.

- [x] **Pick up new files while running.** Station Desk 0.2.5 checks folders about every three seconds, requests iCloud downloads, waits for stable files and retries failed reads. The next automatic slot for that category takes the arrival. Local folder tests cover real audio playback at the next transition. **Still needed:** confirm remote iCloud delivery on the broadcast Mac.
- [x] **Prioritize newer music.** A batch goes in newest first. For later shuffled cycles, give music added within seven days triple selection weight without repeating before exhaustion.

### Not ready to work on

- [ ] **Music genre folders and scheduling rules.** Sort music into genre folders and add scheduling or playback parameters by genre. This needs a separate scoping pass after the library has been reviewed and the genres are known. Do not design the taxonomy or scheduling rules yet.

## B. Make the static website more useful

### Ready to work on

- [x] **Show now playing and the last hour of history.** Shipped on the static site. The page shows current playback and filters actual history to the previous hour; upcoming queue choices remain private. Feed storage is purged to one hour as well; see the purge item above.
- [x] **Link the message group.** The static site links to the KRSJ Google Group at `https://groups.google.com/g/krsj`. The `/members` URL was rejected because it opened a member-list view.

## Completion checks

- Journalism files stay in rotation through the date in their filename. Background cleanup archives expired files without waiting for a scheduled turn.
- The Journalism archive move preserves original audio and filenames and affects only files with valid `YYYY.MM.DD` prefixes whose date has passed.
- The compressor is enabled on the broadcast mix and passes an on-air listening check for level consistency and artifacts.
- Expired history is removed from persistent feed storage and public responses, including after publishing stops; public retention is one hour.
- The site continues to display current playback and only history from the previous hour.
- The Google Group join link opens the group's join flow with the intended membership settings.

## Related implementation notes

- Current feed retention and stale-state behavior are described in [`feed/README.md`](feed/README.md) and [`station-desk/SPEC.md`](station-desk/SPEC.md).
- The website playback display is in [`index.html`](index.html) and [`now-playing.js`](now-playing.js).
