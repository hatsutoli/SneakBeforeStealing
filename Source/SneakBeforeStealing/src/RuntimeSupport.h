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
#include <REL/Version.h>

namespace SBS::RuntimeSupport {
inline constexpr REL::Version SE{1,5,97,0};
inline constexpr REL::Version SteamAE{1,6,1170,0};
// SKSE encodes the store in the low nibble: Bethesda/Steam=0, GOG=1, Epic=2.
// This is NOT the file version used for Address Library's versionlib-...-0.bin.
inline constexpr REL::Version GOG{1,6,1179,1};
inline constexpr REL::Version SteamLatest{1,7,104,0};
constexpr bool Supports(REL::Version version) {
    return version == SE || version == SteamAE || version == GOG || version == SteamLatest;
}
}
