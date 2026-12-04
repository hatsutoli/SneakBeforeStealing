/*
Sneak Before Stealing SKSE
Copyright (C) 2026 hatsutoli

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see https://www.gnu.org/licenses/.

Additional permissions for use with Skyrim, SKSE and Windows are set
out in EXCEPTIONS.md, reproduced from CommonLibSSE-NG.

SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <atomic>
#include <cstdint>

namespace SBS {
enum class WarningMode : int { MessageBox = 0, Notification = 1, Off = 2 };
constexpr WarningMode ParseWarningMode(int value) {
    return value >= 0 && value <= 2 ? static_cast<WarningMode>(value) : WarningMode::MessageBox;
}
inline const char* WarningText(int language) {
    return language == 1 ? "盗むには、先に潜行状態になってください。" : "You must be sneaking before you can steal.";
}

// Presentation only: callers continue to block theft even when this dispatches nothing.
// Backend::Enqueue must drain tasks serially on the game thread. No polling or worker thread.
class WarningDisplay {
public:
    WarningDisplay(std::atomic_bool& active, std::atomic_int& language) : active_(active), language_(language) {}
    WarningMode Mode() const { return mode_.load(); }
    void SetMode(int value) { mode_ = ParseWarningMode(value); }

    template<class Backend> void Queue(Backend backend) {
        if (!active_.load() || Mode() == WarningMode::Off || pending_.exchange(true)) return;
        backend.Enqueue([this, backend] {
            struct Reset { std::atomic_bool& pending; ~Reset() { pending = false; } } reset{pending_};
            // Read the current settings at delivery, so a queued warning cannot override a menu change.
            const auto mode = Mode();
            if (!active_.load() || mode == WarningMode::Off || !backend.Available()) return;
            const auto* text = WarningText(language_.load());
            if (mode == WarningMode::MessageBox) {
                if (!backend.HasMessageBox()) backend.ShowMessageBox(text);
            } else {
                const auto now = backend.NowMilliseconds();
                if (!notified_ || now - lastNotification_ >= 1000) {
                    backend.ShowNotification(text);
                    lastNotification_ = now;
                    notified_ = true;
                }
            }
        });
    }
private:
    std::atomic_bool& active_;
    std::atomic_int& language_;
    std::atomic<WarningMode> mode_{WarningMode::MessageBox};
    std::atomic_bool pending_{false};
    // Accessed only by the serial game-thread task drain.
    std::uint64_t lastNotification_{};
    bool notified_{};
};
}
