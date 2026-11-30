// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <vector>

// Keeps the rotation folders current while the station is running. The folders
// may be synced from another computer (for example iCloud Drive), so listing and
// reading files happens on this background thread: a slow or downloading file
// can never stall audio or the operator's controls. The message thread polls
// take() and applies what changed.
class StationLibraryWatcher final : private juce::Thread {
public:
    struct Seen {
        juce::int64 size = 0, modified = 0;
        bool read = false;                    // false: waiting to see the same size and date twice
        std::optional<station::Track> track;  // empty after reading: not playable audio
    };
    using Snapshot = std::map<juce::String, Seen>;
    struct Update {
        std::vector<station::Track> tracks;
        int unreadable = 0;
    };

    static juce::String wildcard() { return "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg;*.m4a"; }
    static Seen stamp(const juce::File& file) {
        Seen seen;
        seen.size = file.getSize();
        seen.modified = file.getLastModificationTime().toMilliseconds();
        return seen;
    }
    static std::optional<station::Track> readTrack(juce::AudioFormatManager& formats, const juce::File& file, int category) {
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        if (!reader || reader->sampleRate <= 0 || reader->lengthInSamples <= 0) return {};
        auto name = reader->metadataValues.getValue("title", reader->metadataValues.getValue("id3title", file.getFileNameWithoutExtension()));
        if (name.trim().isEmpty()) name = file.getFileNameWithoutExtension();
        auto artist = reader->metadataValues.getValue("artist", reader->metadataValues.getValue("id3artist", ""));
        if (artist.trim().isEmpty()) artist = file.getParentDirectory().getFileName();
        return station::Track { file.getFullPathName().toStdString(), name.toStdString(), artist.toStdString(),
                                double(reader->lengthInSamples) / reader->sampleRate, category };
    }

    explicit StationLibraryWatcher(int intervalMilliseconds = 30000)
        : Thread("Station folder watcher"), interval(intervalMilliseconds) {
        formats.registerBasicFormats();
        startThread(Priority::background);
    }
    ~StationLibraryWatcher() override { signalThreadShouldExit(); notify(); stopThread(10000); }

    // Message thread: a folder was chosen or scanned at launch. `known` is what
    // that scan already read, so the watcher only looks at later changes.
    void setFolder(int category, juce::File folder, Snapshot known) {
        std::lock_guard<std::mutex> lock(mutex);
        folders[size_t(category)] = std::move(folder);
        cache[size_t(category)] = std::move(known);
        ready[size_t(category)].reset();
        ++generation[size_t(category)];
    }
    // A file that failed to load is examined afresh, so it returns to the
    // library once it is readable again (for example after a drive reconnects).
    void forget(const juce::String& path) {
        std::lock_guard<std::mutex> lock(mutex);
        for (size_t c = 0; c < 4; ++c) if (cache[c].erase(path) > 0) ++generation[c];
    }
    std::optional<Update> take(int category) {
        std::lock_guard<std::mutex> lock(mutex);
        auto update = std::move(ready[size_t(category)]);
        ready[size_t(category)].reset();
        return update;
    }
    // One pass over every folder on the calling thread. The background thread
    // uses this; tests call it directly instead of waiting for the interval.
    void scanNow() { for (int c = 0; c < 4; ++c) scan(c); }

private:
    std::mutex mutex, scanning;
    std::array<juce::File, 4> folders;
    std::array<Snapshot, 4> cache;
    std::array<std::optional<Update>, 4> ready;
    std::array<int, 4> generation {};
    std::set<juce::String> requested;
    juce::AudioFormatManager formats;
    const int interval;

    void run() override {
        for (int pass = 1; !threadShouldExit(); ++pass) {
            scanNow();
            // Ask again for placeholder downloads that have not arrived after a while.
            if (pass % 20 == 0) { std::lock_guard<std::mutex> lock(scanning); requested.clear(); }
            wait(interval);
        }
    }
    static std::vector<juce::String> playable(const Snapshot& snapshot) {
        std::vector<juce::String> paths;
        for (const auto& entry : snapshot) if (entry.second.read && entry.second.track) paths.push_back(entry.first);
        return paths;
    }
    void scan(int category) {
        std::lock_guard<std::mutex> pass(scanning);
        juce::File folder; Snapshot known; int started = 0;
        {
            std::lock_guard<std::mutex> lock(mutex);
            folder = folders[size_t(category)]; known = cache[size_t(category)]; started = generation[size_t(category)];
        }
        // A folder that is not there (unmounted drive, sync not ready) keeps the
        // last known list instead of emptying the station.
        if (!folder.isDirectory()) return;
        requestDownloads(folder);
        juce::Array<juce::File> files;
        folder.findChildFiles(files, juce::File::findFiles, true, wildcard());
        Snapshot next; Update update;
        for (const auto& file : files) {
            if (threadShouldExit()) return;
            auto seen = stamp(file);
            auto old = known.find(file.getFullPathName());
            // A new or still-changing file is only read after two passes agree on its
            // size and date, so a copy or download in progress is not taken half-written.
            if (old != known.end() && old->second.size == seen.size && old->second.modified == seen.modified) {
                seen = old->second;
                if (!seen.read) { seen.track = readTrack(formats, file, category); seen.read = true; }
            }
            if (seen.read) { if (seen.track) update.tracks.push_back(*seen.track); else ++update.unreadable; }
            next[file.getFullPathName()] = std::move(seen);
        }
        const bool changed = playable(known) != playable(next);
        std::lock_guard<std::mutex> lock(mutex);
        if (generation[size_t(category)] != started) return; // folder changed meanwhile; the next pass starts over
        cache[size_t(category)] = std::move(next);
        if (changed) ready[size_t(category)] = std::move(update);
    }
    void requestDownloads(const juce::File& folder) {
       #if JUCE_MAC
        // Before macOS 14, an iCloud Drive file that has not been downloaded is a
        // hidden ".name.icloud" placeholder. Ask the system to fetch it; the real
        // file then appears and is picked up by a later pass.
        juce::Array<juce::File> placeholders;
        folder.findChildFiles(placeholders, juce::File::findFiles, true, ".*.icloud");
        for (const auto& placeholder : placeholders) {
            if (threadShouldExit()) return;
            if (!requested.insert(placeholder.getFullPathName()).second) continue;
            juce::StringArray command;
            command.add("/usr/bin/brctl"); command.add("download"); command.add(placeholder.getFullPathName());
            juce::ChildProcess brctl;
            if (brctl.start(command, 0)) brctl.waitForProcessToFinish(10000);
        }
       #else
        juce::ignoreUnused(folder);
       #endif
    }
};
