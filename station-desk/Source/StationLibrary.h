// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <map>
#include <mutex>
#include <optional>
#include <vector>
#include <sys/stat.h>
#include <stdio.h>

bool stationRequestDownload(const char* path, bool placeholder);
double stationAddedTime(const char* path);

// The background thread owns filesystem polling, downloads and archive moves.
// The message thread takes complete snapshots, never a partial scan.
class StationLibraryWatcher final : private juce::Thread {
public:
    struct Seen {
        juce::int64 size = 0, modified = 0;
        uint64_t inode = 0;
        bool local = false, read = false;
        int retry = 0;
        std::optional<station::Track> track;
        bool matches(const Seen& other) const {
            return size == other.size && modified == other.modified && inode == other.inode && local == other.local;
        }
    };
    using Snapshot = std::map<juce::String, Seen>;
    struct Update {
        std::vector<station::Track> tracks;
        int unreadable = 0, archiveFailures = 0;
    };

    static int today() {
        auto now = juce::Time::getCurrentTime();
        return now.getYear()*10000 + (now.getMonth()+1)*100 + now.getDayOfMonth();
    }
    static bool expired(const juce::File& file, int category, int date) {
        return category == 2 && station::expiredOn(file.getFileName().toStdString(), date);
    }
    static juce::String wildcard() { return "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg;*.m4a"; }
    static auto audioFiles(const juce::File& folder) {
        return folder.findChildFiles(juce::File::findFiles | juce::File::ignoreHiddenFiles, true,
                                     wildcard(), juce::File::FollowSymlinks::no);
    }
    static Seen stamp(const juce::File& file) {
        Seen seen;
        struct stat st {};
        if (lstat(file.getFullPathName().toRawUTF8(), &st) == 0 && S_ISREG(st.st_mode)) {
            seen.size = st.st_size;
            seen.modified = st.st_mtimespec.tv_sec * 1000000000LL + st.st_mtimespec.tv_nsec;
            seen.inode = st.st_ino;
            seen.local = !(st.st_flags & SF_DATALESS);
        }
        return seen;
    }
    static bool available(const juce::File& file) {
        auto state = stamp(file);
        return state.inode && !stationRequestDownload(file.getFullPathName().toRawUTF8(), !state.local);
    }
    static std::optional<station::Track> readTrack(juce::AudioFormatManager& formats, const juce::File& file, int category) {
        if (!available(file)) return {};
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        if (!reader || reader->sampleRate <= 0 || reader->lengthInSamples <= 0) return {};
        auto name = reader->metadataValues.getValue("title", reader->metadataValues.getValue("id3title", file.getFileNameWithoutExtension()));
        if (name.trim().isEmpty()) name = file.getFileNameWithoutExtension();
        auto artist = reader->metadataValues.getValue("artist", reader->metadataValues.getValue("id3artist", ""));
        if (artist.trim().isEmpty()) artist = file.getParentDirectory().getFileName();
        auto added = stationAddedTime(file.getFullPathName().toRawUTF8());
        if (added <= 0) added = file.getCreationTime().toMilliseconds() / 1000.0;
        return station::Track { file.getFullPathName().toStdString(), name.toStdString(), artist.toStdString(),
                                double(reader->lengthInSamples) / reader->sampleRate, category, 0, added };
    }

    explicit StationLibraryWatcher(int intervalMilliseconds = 3000)
        : Thread("Station folder watcher"), interval(intervalMilliseconds) {
        formats.registerBasicFormats();
        if (interval > 0) startThread(Priority::background);
    }
    ~StationLibraryWatcher() override { signalThreadShouldExit(); notify(); stopThread(10000); }

    void setFolder(int category, juce::File folder, Snapshot known) {
        std::lock_guard<std::mutex> lock(mutex);
        folders[category] = std::move(folder);
        cache[category] = std::move(known);
        ready[category].reset();
        ++generation[category];
        notify();
    }
    void forget(const juce::String& path) {
        std::lock_guard<std::mutex> lock(mutex);
        for (size_t c = 0; c < 4; ++c) if (cache[c].erase(path) > 0) {
            ++generation[c];
            if (ready[c]) {
                auto& tracks = ready[c]->tracks;
                tracks.erase(std::remove_if(tracks.begin(), tracks.end(), [&](const station::Track& t) {
                    return t.path == path.toStdString();
                }), tracks.end());
            }
        }
    }
    std::optional<Update> take(int category) {
        std::lock_guard<std::mutex> lock(mutex);
        auto update = std::move(ready[category]);
        ready[category].reset();
        return update;
    }
    void scanNow(int date = today()) { for (int c = 0; c < 4; ++c) scan(c, date); }

private:
    std::mutex mutex, scanning;
    std::array<juce::File, 4> folders;
    std::array<Snapshot, 4> cache;
    std::array<std::optional<Update>, 4> ready;
    std::array<int, 4> generation {}, failures {};
    juce::AudioFormatManager formats;
    const int interval;

    void run() override {
        while (!threadShouldExit()) { scanNow(); wait(interval); }
    }
    static bool archive(const juce::File& folder, const juce::File& file) {
        auto root = folder.getSiblingFile("Archive");
        auto year = root.getChildFile(file.getFileName().substring(0, 4));
        if (root.isSymbolicLink() || year.isSymbolicLink() || !year.createDirectory()) return false;
        auto destination = year.getChildFile(file.getFileName());
        // JUCE moveFileTo can remove an existing destination. Use an atomic
        // no-replace rename, including when two nested files have the same name.
        return renamex_np(file.getFullPathName().toRawUTF8(), destination.getFullPathName().toRawUTF8(), RENAME_EXCL) == 0;
    }
    void scan(int category, int date) {
        std::lock_guard<std::mutex> pass(scanning);
        juce::File folder; Snapshot known; int started = 0;
        {
            std::lock_guard<std::mutex> lock(mutex);
            folder = folders[category]; known = cache[category]; started = generation[category];
        }
        if (folder == juce::File() || !folder.isDirectory()) return;
        // Older iCloud Drive volumes expose .name.ext.icloud instead of name.ext.
        for (const auto& placeholder : folder.findChildFiles(juce::File::findFiles, true, ".*.icloud", juce::File::FollowSymlinks::no)) {
            if (threadShouldExit()) return;
            auto name = placeholder.getFileNameWithoutExtension().substring(1);
            auto target = placeholder.getSiblingFile(name);
            if (target.hasFileExtension("wav;aif;aiff;mp3;flac;ogg;m4a"))
                stationRequestDownload(target.getFullPathName().toRawUTF8(), true);
        }
        Snapshot next; Update update;
        bool changed = false;
        for (const auto& file : audioFiles(folder)) {
            if (threadShouldExit()) return;
            auto seen = stamp(file);
            if (!seen.inode) continue;
            const auto& path = file.getFullPathName();
            auto old = known.find(path);
            const bool stable = old != known.end() && old->second.matches(seen);
            if (stable) seen = std::move(old->second);
            else if (old != known.end() && old->second.read) changed = true;
            if (old != known.end()) known.erase(old);
            if (!seen.local) {
                if (seen.retry <= 0) { stationRequestDownload(path.toRawUTF8(), true); seen.retry = 10; }
                else --seen.retry;
            } else if (stable && expired(file, category, date)) {
                if (seen.track) changed = true;
                seen.track.reset(); seen.read = false;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    if (generation[category] != started) return;
                }
                if (archive(folder, file)) continue;
                ++update.archiveFailures;
            } else if (stable && !seen.track) {
                if (seen.retry <= 0) {
                    seen.track = readTrack(formats, file, category);
                    if (seen.track || !seen.read) changed = true;
                    seen.read = true;
                    seen.retry = 9; // transient decoder failures can recover without a new timestamp
                } else --seen.retry;
            }
            next.emplace(path, std::move(seen));
        }
        if (!folder.isDirectory() || threadShouldExit()) return;
        changed |= !known.empty() || failures[category] != update.archiveFailures;
        if (changed) for (const auto& entry : next) {
            const auto& seen = entry.second;
            if (seen.track) update.tracks.push_back(*seen.track);
            else if (seen.read) ++update.unreadable;
        }
        std::lock_guard<std::mutex> lock(mutex);
        if (generation[category] != started) return;
        failures[category] = update.archiveFailures;
        cache[category] = std::move(next);
        if (changed) ready[category] = std::move(update);
    }
};
