// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef STATION_PLAYLIST_HEADER
#define STATION_PLAYLIST_HEADER "../Source/StationPlaylist.h"
#endif
#include STATION_PLAYLIST_HEADER
#include <iostream>
#include <set>
#include <limits>
using namespace station;
static int failures = 0, checks = 0;
static void check(bool ok, const char* name) {
    ++checks; if (!ok) ++failures;
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
}
static Track music(std::string name, double seconds = 240) { return {name, name, "Artist", seconds, 0}; }
static Playlist example() {
    Playlist p(17);
    p.setLibrary(0, {music("A"), music("B"), music("C"), music("D")});
    p.setLibrary(1, {{"promo", "Promo", "", 30, 1}});
    p.rules[0] = {2, 2};
    return p;
}
int main() {
    {
        auto p = example(); p.fill();
        check(p.queuedSeconds() >= 3600 && p.queuedSeconds() < 3840, "preview.covers_one_hour_with_final_track");
        check(p.upcoming[0].category == 0 && p.upcoming[1].category == 0 && p.upcoming[2].category == 1,
              "preview.every_two_music_slots_places_promo_in_visible_queue");
        std::set<std::string> cycle;
        int firstCycle = 0; bool unique = true;
        for (const auto& t : p.upcoming) if (t.category == 0 && firstCycle++ < 4)
            unique = cycle.insert(t.path).second && unique;
        check(unique && cycle.size() == 4, "shuffle.first_cycle_has_no_repeated_music");
        std::string previous; bool noAdjacent = true;
        for (const auto& t : p.upcoming) if (t.category == 0) {
            noAdjacent = noAdjacent && previous != t.path; previous = t.path;
        }
        check(noAdjacent, "shuffle.no_immediate_repeat_at_cycle_boundary");
        auto first = p.upcoming[0].path, second = p.upcoming[1].path, third = p.upcoming[2].path;
        p.advance(0); check(p.current->path == first, "playback.starts_first_preview_item");
        p.advance(1); check(p.current->path == second, "skip.advances_to_second_visible_item");
        p.advance(1); check(p.current->path == third && p.current->category == 1, "skip.follows_visible_insertion_after_two_music_slots");
        check(p.queuedSeconds() + p.current->seconds >= 3600, "preview.replenishes_during_continuous_playback");
    }
    {
        Playlist ordered;
        ordered.add(music("Unique A")); ordered.add(music("Unique B")); ordered.add(music("Unique C"));
        ordered.advance(0);
        check(ordered.current->path == "Unique A" && ordered.upcoming.front().path == "Unique B",
              "playback.starts_first_visible_item");
        check(!ordered.moveSlot(ordered.current->slot,1),"edit.drag_of_already_started_track_is_ignored");
        auto dragged=ordered.upcoming.front().slot;
        ordered.add(music("Unique D"));
        check(ordered.moveSlot(dragged,2)&&ordered.upcoming[2].path=="Unique B",
              "edit.drag_uses_occurrence_identity_after_current_row_changes");
    }
    {
        auto natural = example(), skipped = example(); natural.fill(); skipped.fill();
        bool same = true;
        for (int i = 0; i < 30; ++i) {
            natural.advance(natural.current ? natural.current->seconds : 0);
            skipped.advance(skipped.current ? 1 : 0);
            same = same && natural.current->path == skipped.current->path;
        }
        check(same, "playback.skip_and_natural_end_preserve_same_preselected_order");
        auto p = example(); p.fill();
        auto moved = p.upcoming[2].path; p.move(2, 0);
        check(p.upcoming.front().path == moved, "edit.operator_can_move_promo_ahead_of_rule_position");
        std::vector<std::string> edited;
        for (const auto& t : p.upcoming) edited.push_back(t.path);
        p.rules[0] = {2, 9}; p.rebuild();
        bool kept = p.upcoming.size() >= edited.size();
        for (size_t i = 0; i < edited.size(); ++i) kept = kept && p.upcoming[i].path == edited[i];
        check(kept, "edit.rule_changes_preserve_entire_operator_edited_order");
        auto count = p.upcoming.size(); p.fill();
        check(p.upcoming.size() == count, "preview.refill_does_not_reshuffle_or_duplicate_existing_items");
        p.advance(0); check(p.current->path == moved, "edit.playback_honors_moved_item");
        check(!p.move(99999, 0), "edit.invalid_move_is_ignored");
    }
    {
        auto p = example(); p.fill();
        p.rules[0] = {2, 1}; p.rebuild();
        check(p.upcoming[1].category == 1, "config.untouched_preview_updates_when_cadence_changes");
        p.rules[0] = {1, 1}; p.rebuild();
        check(std::all_of(p.upcoming.begin(), p.upcoming.end(), [](const Track& t) {return t.category == 0;}),
              "config.off_excludes_generated_insertions");
        p.add(music("Manual", 100)); p.rules[0] = {2, 1}; p.rebuild();
        check(std::any_of(p.upcoming.begin(), p.upcoming.end(), [](const Track& t) {return t.path == "Manual";}),
              "edit.manually_added_track_survives_configuration_changes");
        p.upcoming.front() = music("Unique manual", 180); p.remove(0); p.fill();
        check(std::none_of(p.upcoming.begin(), p.upcoming.end(), [](const Track& t) {return t.path == "Unique manual";}),
              "edit.removal_is_respected_when_preview_refills");
    }
    {
        Playlist p(9); p.setLibrary(0, {music("Long", 420)});
        p.setLibrary(1, {{"promo", "Promo", "", 30, 1}}); p.rules[0] = {3, 10}; p.fill();
        check(p.upcoming[0].category == 0 && p.upcoming[1].category == 0 && p.upcoming[2].category == 1,
              "minutes.inserts_at_first_boundary_after_interval");
        Playlist empty; empty.fill(); check(empty.upcoming.empty(), "library.empty_does_not_spin");
        Playlist invalid; invalid.setLibrary(0, {music("Zero", 0), music("NaN", std::numeric_limits<double>::quiet_NaN())});
        invalid.fill(); check(invalid.upcoming.empty(), "library.nonpositive_and_nonfinite_durations_rejected");
        Playlist single; single.setLibrary(0, {music("Only", 600)}); single.fill();
        check(single.upcoming.size() == 6, "shuffle.small_library_repeats_for_continuity");
        Playlist longTrack; longTrack.setLibrary(0, {music("Long", 7200)}); longTrack.fill();
        check(longTrack.upcoming.size() == 1, "preview.does_not_cut_long_tracks_at_one_hour");
    }
    {
        constexpr int64_t minute = 60000;
        check(Playlist::firstMarker(9*60*minute, (9*60+5)*minute) == 9*60*minute,
              "marker.includes_exact_start_boundary");
        check(!Playlist::firstMarker((9*60+7)*minute, (9*60+12)*minute), "marker.omits_track_with_no_quarter_hour");
        check(Playlist::firstMarker((9*60+7)*minute, (9*60+50)*minute) == (9*60+15)*minute,
              "marker.long_track_shows_only_first_quarter_hour");
        check(!Playlist::firstMarker((9*60+7)*minute, (9*60+15)*minute), "marker.excludes_end_boundary_owned_by_next_track");
        check(Playlist::firstMarker((23*60+58)*minute, (24*60+6)*minute) == 24*60*minute,
              "marker.crosses_midnight");
        History h; int64_t now = 3*60*60*1000;
        h.start({"a","Song A","Artist","music"}, now-8000000); h.stop(now-7300000);
        h.start({"b","Song B","Artist","music"}, now-3500000); h.stop(now-3000000);
        h.start({"c","Remote DJ — Alice","","remote"},now-1000);
        check(h.played.size() == 1 && h.played.front().id == "b", "history.keeps_events_overlapping_last_hour");
        check(h.live && h.live->kind == "remote", "history.remote_session_is_current_without_invented_song_metadata");
        h.stop(now); check(h.played.size() == 2 && !h.live, "history.stopped_is_not_now_playing");
        h.prune(now+3600000); check(h.played.empty(), "history.expires_without_new_playback");
    }
    {
        // Files arriving in a watched folder while the station is running.
        auto p = example(); p.fill();
        const auto original = p.upcoming.front();
        auto updated = p.libraries[0];
        updated.push_back(music("New"));
        p.refreshLibrary(0, updated);
        check(p.upcoming[0].path == "New" && p.upcoming[1].slot == original.slot,
              "refresh.new_music_gets_next_slot_and_displaced_track_is_kept");
        check(p.upcoming[2].path == "promo", "refresh.preserves_insert_cadence");
        std::set<std::string> firstCycle;
        for (const auto& row : p.upcoming) if (!row.category && !firstCycle.insert(row.path).second) break;
        check(firstCycle.size() == 5, "refresh.no_repeats_before_expanded_cycle_finishes");
        const auto before = p.upcoming;
        p.refreshLibrary(0, updated);
        check(before.size() == p.upcoming.size() && std::equal(before.begin(), before.end(), p.upcoming.begin(),
              [](const Track& a, const Track& b){return a.slot == b.slot;}), "refresh.unchanged_folder_adds_nothing");
        p.refreshLibrary(0, {music("A"), music("B")});
        check(p.libraries[0].size() == 2 && std::none_of(p.bags[0].begin(), p.bags[0].end(),
              [](const Track& t) {return t.path != "A" && t.path != "B";}), "refresh.removed_files_leave_library_and_cycle");

        check(std::all_of(p.upcoming.begin(), p.upcoming.end(), [](const Track& t) {
            return t.category != 0 || t.path == "A" || t.path == "B";}), "refresh.removed_files_are_not_chosen_again");
        Playlist first(3); first.refreshLibrary(0, {music("Only", 600)}); first.fill();
        check(first.upcoming.size() == 6, "refresh.first_files_start_an_empty_station");
        Playlist bad(3); bad.refreshLibrary(0, {music("Zero", 0)});
        check(bad.libraries[0].empty() && bad.bags[0].empty(), "refresh.rejects_invalid_durations");
    }
    {
        auto p = example(); p.fill(); p.advance(0); p.advance(240);
        auto held = p.current->slot;
        auto updated = p.libraries[0];
        auto first = music("Older arrival"), last = music("Latest arrival");
        first.added = 10; last.added = 20;
        updated.push_back(last); updated.push_back(first);
        p.refreshLibrary(0, updated, 100);
        check(p.current->slot == held && p.upcoming[0].category == 1 && p.upcoming[1].path == last.path
              && p.upcoming[2].path == first.path, "refresh.held_row_and_due_promo_precede_newest_first_batch");
        p.move(2, 0);
        auto edited = p.upcoming;
        updated.push_back(music("After edit"));
        p.refreshLibrary(0, updated, 100);
        check(p.protectedPrefix == edited.size() && std::equal(edited.begin(), edited.end(), p.upcoming.begin(),
              [](const Track& a, const Track& b){return a.slot == b.slot;}), "refresh.respects_operator_order");
        p.advance(100); p.advance(240);
        check(std::any_of(p.upcoming.begin(), p.upcoming.end(), [](const Track& t){return t.path == "After edit";}),
              "refresh.priority_survives_full_pinned_hour");
        Playlist emptyCategory;
        emptyCategory.setLibrary(0, {music("Song")});
        emptyCategory.rules[1] = {2, 1};
        emptyCategory.fill(); emptyCategory.advance(0);
        emptyCategory.refreshLibrary(2, {{"report", "Report", "", 30, 2}}, 90);
        check(emptyCategory.upcoming.front().path == "report", "refresh.first_report_fills_overdue_slot");
        Playlist tiny;
        tiny.setLibrary(0, {music("Tiny", 1.0/48000)}); tiny.fill();
        check(tiny.upcoming.size() == 5000, "preview.tiny_file_cannot_exhaust_memory");
    }
    {
        int recentFirst = 0;
        auto fresh = music("Recent", 3600); fresh.added = double(std::time(nullptr));
        for (int seed = 0; seed < 500; ++seed) {
            Playlist p(seed);
            p.setLibrary(0, {music("Old", 3600), fresh});
            p.fill();
            if (p.upcoming.front().path == "Recent") ++recentFirst;
        }
        check(recentFirst > 320 && recentFirst < 430, "shuffle.recent_music_favoured_without_excluding_older_music");
    }
    {
        // A leading YYYY.MM.DD is an expiry date: air through that day, retire afterwards.
        check(expiryDate("2026.12.05 City council.mp3") == 20261205, "expiry.reads_leading_date");
        check(!expiryDate("City council 2026.12.05.mp3") && !expiryDate("2026-12-05 x.mp3") && !expiryDate("2026.13.01 x.mp3")
              && !expiryDate("2026.02.30 x.mp3") && !expiryDate("2026.1.5 x.mp3") && !expiryDate("short"), "expiry.ignores_names_without_a_valid_leading_date");
        check(expiryDate("2028.02.29 leap.mp3") == 20280229 && !expiryDate("2026.02.29 x.mp3"), "expiry.knows_leap_years");
        check(!expiredOn("2026.12.05 x.mp3", 20261204) && !expiredOn("2026.12.05 x.mp3", 20261205), "expiry.airs_through_its_date");
        check(expiredOn("2026.12.05 x.mp3", 20261206) && expiredOn("2026.12.31 x.mp3", 20270101), "expiry.retires_the_day_after");
        check(!expiredOn("evergreen.mp3", 29991231), "expiry.undated_files_never_expire");
        const int today = 20261201;
        Playlist p(5);
        p.setLibrary(0, {music("A"), music("B"), music("C")});
        p.setLibrary(2, {{"2026.11.30 old.mp3", "Old", "", 60, 2}, {"2026.12.01 today.mp3", "Today", "", 60, 2},
                         {"2027.01.15 later.mp3", "Later", "", 60, 2}, {"evergreen.mp3", "Evergreen", "", 60, 2}});
        p.rules[1] = {2, 1};
        std::vector<std::string> retired;
        p.retire = [&](const Track& t) {
            if (t.category != 2 || !expiredOn(t.path, today)) return false;
            retired.push_back(t.path); return true;
        };
        p.fill();
        std::set<std::string> aired;
        for (const auto& t : p.upcoming) if (t.category == 2) aired.insert(t.path);
        check(!aired.count("2026.11.30 old.mp3") && aired.size() == 3, "expiry.expired_item_is_never_scheduled_and_the_rest_are");
        check(retired == std::vector<std::string>{"2026.11.30 old.mp3"} && p.libraries[2].size() == 3, "expiry.expired_item_is_retired_once_when_selected");
        Playlist all(5);
        all.setLibrary(0, {music("A")});
        all.setLibrary(2, {{"2020.01.01 a.mp3", "a", "", 60, 2}, {"2020.01.02 b.mp3", "b", "", 60, 2}});
        all.rules[1] = {2, 1};
        all.retire = [&](const Track& t) { return t.category == 2 && expiredOn(t.path, today); };
        all.fill();
        check(all.queuedSeconds() >= 3600 && all.libraries[2].empty()
              && std::all_of(all.upcoming.begin(), all.upcoming.end(), [](const Track& t) {return t.category == 0;}),
              "expiry.folder_of_only_expired_items_does_not_stall_rotation");
    }
    std::cout << "SUMMARY " << checks-failures << " passed " << failures << " failed\n";
    return failures ? 1 : 0;
}
