# Project instructions

## KRSJ handoff

- The project roadmap and current feature status live in [FEATURE-TRACKING.md](FEATURE-TRACKING.md). Read it before choosing the next task.
- The repository contains the GitHub Pages site, the macOS Station Desk app under `station-desk/`, and the Cloudflare Worker/D1 playback feed under `feed/`.
- The static site shows now playing and one hour of history. It links to the KRSJ Google Group at `https://groups.google.com/g/krsj`. The feed worker stores and serves one hour and purges expired history hourly.
- The source is at Station Desk 0.2.3 (live folder refresh, restored-queue fix, feed purge fix). As of November 30, 2026 it has not been built, run through the native test suite, or released; `station-desk/tests/VALIDATION.md` still describes 0.2.0. Earlier releases include parent-folder artist fallback and the broadcast compressor. The compressor's on-air listening check is still outstanding.
- The user prefers Cloudflare setup guidance that follows the current UI step by step; previous instructions did not match the screen.

## Station Desk production releases

- Increment the user-visible semantic version for each production release so the version in the app header identifies which release is installed. Use a patch increment for routine fixes and small improvements, and choose a minor or major increment when the scope warrants it.
- Keep the app version, window/header version, installer filename, release title, and release tag aligned.
- Do not publish a new production release identified only by an increasing build or workflow-run number. Build numbers may remain in internal CI metadata, but they are not a substitute for the app version.
- The source version is 0.2.3; plan the next routine production release after it as 0.2.4 unless the scope warrants a minor or major version bump. The release workflow hard-codes the version in its tag, title, and filenames, so update it with every version change.
- Version references currently include `station-desk/Source/StationApplication.h`, `station-desk/upstream.patch`, `station-desk/scripts/package-dmg.sh`, and `.github/workflows/station-desk.yml`; keep them in sync.
