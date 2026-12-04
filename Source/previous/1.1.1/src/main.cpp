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

#include "pch.h"
#include "WarningDisplay.h"
#include <RE/S/SendHUDMessage.h>

namespace SBS {
std::filesystem::path configPath;
std::atomic_bool enabled{true};
std::atomic_int language{1}; // 0 English, 1 Japanese
WarningDisplay warningDisplay{enabled, language};
bool saved = true;
std::string runtime;

void ReadConfig() {
    configPath = std::filesystem::absolute(L"Data/SKSE/Plugins/SneakBeforeStealing.ini");
    enabled = GetPrivateProfileIntW(L"General", L"Enabled", 1, configPath.c_str()) != 0;
    language = GetPrivateProfileIntW(L"General", L"Language", 1, configPath.c_str()) == 0 ? 0 : 1;
    warningDisplay.SetMode(static_cast<int>(GetPrivateProfileIntW(L"General", L"WarningMode", 0, configPath.c_str())));
}
void SaveConfig() {
    // Same-directory atomic replacement: an interrupted write preserves the old settings.
    const std::filesystem::path path(configPath), temp = path.wstring() + L".tmp";
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    out << "[General]\r\nEnabled=" << (enabled.load() ? 1 : 0)
        << "\r\nLanguage=" << language.load()
        << "\r\nWarningMode=" << static_cast<int>(warningDisplay.Mode()) << "\r\n";
    out.close();
    saved = !out.fail() && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!saved) SKSE::log::error("Could not persist settings; current session still uses new values");
}
bool NeedsSneak() {
    auto* player = RE::PlayerCharacter::GetSingleton();
    return enabled.load(std::memory_order_relaxed) && player && !player->IsSneaking();
}
struct GameWarningBackend {
    void Enqueue(std::function<void()> task) const { SKSE::GetTaskInterface()->AddTask(std::move(task)); }
    bool Available() const { return RE::UI::GetSingleton() != nullptr; }
    bool HasMessageBox() const {
        auto* ui = RE::UI::GetSingleton();
        return ui && ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME);
    }
    std::uint64_t NowMilliseconds() const { return GetTickCount64(); }
    void ShowMessageBox(const char* text) const { RE::DebugMessageBox(text); }
    void ShowNotification(const char* text) const { RE::SendHUDMessage::ShowHUDMessage(text, nullptr, true); }
};
void Warn() { warningDisplay.Queue(GameWarningBackend{}); }
bool Crime(RE::TESObjectREFR* ref) { return ref && ref->IsCrimeToActivate(); }

// Vtable hooks have no instruction-boundary or call-site offsets. Preserve each original separately.
template<class T> struct Activation {
    static inline REL::Relocation<bool(*)(T*, RE::TESObjectREFR*, RE::TESObjectREFR*, std::uint8_t, RE::TESBoundObject*, std::int32_t)> original;
    static bool Thunk(T* self, RE::TESObjectREFR* target, RE::TESObjectREFR* activator, std::uint8_t arg, RE::TESBoundObject* object, std::int32_t count) {
        if constexpr (std::is_same_v<T, RE::TESObjectCONT>) {
            // Lockpicking is separate from taking property. Check again after unlocking.
            if (target && target->IsLocked()) return original(self, target, activator, arg, object, count);
        }
        if (activator && activator == RE::PlayerCharacter::GetSingleton() && NeedsSneak() && Crime(target)) {
            Warn(); return false;
        }
        return original(self, target, activator, arg, object, count);
    }
    static void Install() {
        REL::Relocation<std::uintptr_t> table{T::VTABLE[0]};
        original = table.write_vfunc(0x37, Thunk);
    }
};
struct Pickup {
    static inline REL::Relocation<void(*)(RE::Actor*, RE::TESObjectREFR*, std::int32_t, bool, bool)> original;
    static void Thunk(RE::Actor* self, RE::TESObjectREFR* ref, std::int32_t count, bool arg, bool sound) {
        if (NeedsSneak() && Crime(ref)) { Warn(); return; }
        original(self, ref, count, arg, sound);
    }
};

bool ContainerTheft(bool all) {
    if (!NeedsSneak()) return false;
    auto* ui = RE::UI::GetSingleton();
    auto menu = ui ? ui->GetMenu<RE::ContainerMenu>() : nullptr;
    if (!menu) return false;
    auto target = RE::TESObjectREFR::LookupByHandle(RE::ContainerMenu::GetTargetRefHandle());
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!target || target.get() == player) return false;
    if (all) {
        if (RE::ContainerMenu::GetContainerMode() == RE::ContainerMenu::ContainerMode::kPickpocket) return true;
        // Take All is all-or-nothing: never silently take only the legal part of a stack/list.
        for (auto& [object, data] : target->GetInventory()) {
            auto* entry = data.second.get();
            if (data.first > 0 && entry && !entry->IsOwnedBy(player, entry->GetOwner() ? entry->GetOwner() : target->GetOwner(), true)) return true;
        }
        return false;
    }
    auto* list = menu->GetRuntimeData().itemList;
    auto* item = list ? list->GetSelectedItem() : nullptr;
    if (!item || !item->data.objDesc) return false;
    auto owner = RE::TESObjectREFR::LookupByHandle(item->data.owner);
    if (owner.get() == player) return false; // depositing, never stealing
    if (RE::ContainerMenu::GetContainerMode() == RE::ContainerMenu::ContainerMode::kPickpocket) return true;
    auto* entry = item->data.objDesc;
    return !entry->IsOwnedBy(player, entry->GetOwner() ? entry->GetOwner() : target->GetOwner(), true);
}
struct Delegate {
    static inline REL::Relocation<void(*)(RE::FxDelegate*, RE::GFxMovieView*, const char*, const RE::GFxValue*, std::uint32_t)> original;
    static void Thunk(RE::FxDelegate* self, RE::GFxMovieView* movie, const char* name, const RE::GFxValue* args, std::uint32_t count) {
        if (name && NeedsSneak()) {
            const std::string_view method(name);
            if ((method == "ItemTransfer" || method == "TakeAll") && ContainerTheft(method == "TakeAll")) {
                Warn(); return;
            }
        }
        original(self, movie, name, args, count);
    }
};

// Minimal published SMF C API bindings. No direct ImGui link and no framework binary bundled.
namespace Menu {
HMODULE module{};
template<class T> T Get(const char* name) { return reinterpret_cast<T>(GetProcAddress(module, name)); }
using RenderFn = void(__stdcall*)();
using AddFn = void(*)(const char*, RenderFn);
using TextFn = void(*)(const char*, const char*);
using CheckFn = bool(*)(const char*, bool*);
using ComboFn = bool(*)(const char*, int*, const char* const*, int, int);
using VoidFn = void(*)();
using WidthFn = void(*)(float);
using WrapFn = void(*)(float);
struct Vec2 { float x, y; };
using AvailableFn = void(*)(Vec2*);
using FontSizeFn = float(*)();
AvailableFn available{}; FontSizeFn fontSize{};
TextFn text{}; CheckFn check{}; ComboFn combo{}; VoidFn separator{}, spacing{}, popWrap{}; WidthFn width{}; WrapFn wrap{};
void Text(const char* value) { wrap(0.0f); text(value, nullptr); popWrap(); }
void __stdcall Render() {
    bool jp = language.load() == 1;
    Text("Sneak Before Stealing");
    Text(("Runtime: " + runtime + " | v1.1.1").c_str());
    separator(); spacing();
    bool active = enabled.load();
    if (check(jp ? "機能を有効にする###Enabled" : "Enable theft restriction###Enabled", &active)) { enabled = active; SaveConfig(); }
    spacing();
    int selected = language.load();
    const char* choices[]{"English", "日本語"};
    Text("Language / 言語");
    Vec2 room{}; available(&room);
    width((std::max)(1.0f, (std::min)(room.x, fontSize() * 18.0f)));
    if (combo("###Language", &selected, choices, 2, -1)) { language = selected; SaveConfig(); jp = selected == 1; }
    spacing();
    Text(jp ? "警告の表示方法" : "Warning display");
    const char* warningChoicesEn[]{"MessageBox (default)", "Top-left notification", "Off"};
    const char* warningChoicesJp[]{"MessageBox（初期値）", "左上の通知", "非表示"};
    int mode = static_cast<int>(warningDisplay.Mode());
    available(&room);
    width((std::max)(1.0f, (std::min)(room.x, fontSize() * 22.0f)));
    if (combo("###WarningMode", &mode, jp ? warningChoicesJp : warningChoicesEn, 3, -1)) {
        warningDisplay.SetMode(mode); SaveConfig();
    }
    Text(jp ? "非表示でも、立ったまま盗む操作は引き続き防止します。" : "Off hides warnings only. Theft is still blocked while standing.");
    if (warningDisplay.Mode() == WarningMode::Notification)
        Text(jp ? "通知は標準HUDの通知欄に表示します。連打時は1秒に1回までです。" : "Uses the standard HUD notification area, at most once per second.");
    spacing(); separator(); spacing();
    Text(jp ? "動作" : "Behavior");
    Text(jp ? "立っている間：盗む操作を止め、選択した方法で警告します。" : "Standing: theft is blocked; warnings follow your display setting.");
    Text(jp ? "潜行中：誰に見られていても、盗む操作を許可します。" : "Sneaking: theft is allowed, even while detected.");
    Text(jp ? "目撃時の賞金・犯罪処理、盗品扱いは通常どおりです。" : "Normal crime, bounty and stolen-item rules still apply.");
    Text(jp ? "無効時：通常のゲーム動作に戻ります。" : "Disabled: normal game behavior.");
    spacing(); separator(); spacing();
    Text(jp ? "警告文のプレビュー（非表示設定でもここには表示）" : "Warning text preview (shown here even when warnings are Off)");
    Text(WarningText(language.load()));
    spacing();
    Text(saved ? (jp ? "変更は自動保存され、次回起動時にも適用されます。" : "Changes are saved automatically and persist across restarts.")
               : (jp ? "保存に失敗しました。現在の起動中のみ適用されます。" : "Save failed. Changes apply to this session only."));
}
void Register() {
    module = GetModuleHandleW(L"SKSEMenuFramework.dll");
    if (!module) { SKSE::log::warn("SMF missing; configure via INI instead"); return; }
    auto add = Get<AddFn>("AddSectionItem");
    text = Get<TextFn>("igTextUnformatted"); check = Get<CheckFn>("igCheckbox"); combo = Get<ComboFn>("igCombo_Str_arr");
    separator = Get<VoidFn>("igSeparator"); spacing = Get<VoidFn>("igSpacing"); width = Get<WidthFn>("igSetNextItemWidth");
    wrap = Get<WrapFn>("igPushTextWrapPos"); popWrap = Get<VoidFn>("igPopTextWrapPos");
    available = Get<AvailableFn>("igGetContentRegionAvail"); fontSize = Get<FontSizeFn>("igGetFontSize");
    if (!add || !text || !check || !combo || !separator || !spacing || !width || !wrap || !popWrap || !available || !fontSize) { SKSE::log::error("SMF API exports missing; UI registration skipped"); return; }
    add("Sneak Before Stealing/Settings", Render);
    SKSE::log::info("SMF page registered: Sneak Before Stealing/Settings");
}
}

void Install() {
    Activation<RE::TESBoundObject>::Install();
    Activation<RE::TESObjectMISC>::Install(); Activation<RE::TESObjectWEAP>::Install();
    Activation<RE::TESObjectARMO>::Install();
    // Owned books may be read legally. Their actual Take action is guarded by Pickup.
    Activation<RE::TESObjectCONT>::Install(); Activation<RE::TESObjectLIGH>::Install();
    Activation<RE::AlchemyItem>::Install(); Activation<RE::IngredientItem>::Install();
    Activation<RE::ScrollItem>::Install(); Activation<RE::TESSoulGem>::Install();
    Activation<RE::TESAmmo>::Install(); Activation<RE::TESKey>::Install();
    Activation<RE::TESFlora>::Install(); Activation<RE::TESObjectTREE>::Install();
    REL::Relocation<std::uintptr_t> player{RE::PlayerCharacter::VTABLE[0]};
    Pickup::original = player.write_vfunc(0xCC, Pickup::Thunk);
    REL::Relocation<std::uintptr_t> delegate{RE::FxDelegate::VTABLE[0]};
    Delegate::original = delegate.write_vfunc(1, Delegate::Thunk);
    SKSE::log::info("Theft hooks installed (world activation, pickup, container callbacks)");
}
}

using namespace REL::literals;
// Explicit zero-terminated metadata: the declaration helper's unused VersionNumber
// slots default to 1.0.0 rather than zero in this CommonLib revision.
SKSEPluginVersion = [] {
    SKSE::PluginVersionData data;
    data.PluginVersion({1,1,1,0});
    data.PluginName("SneakBeforeStealing"); data.AuthorName("Custom build");
    data.UsesNoStructs();
    data.CompatibleVersions({{1,5,97,0}, {1,6,1170,0}, {1,6,1179,0}, {1,7,104,0}});
    return data;
}();
SKSE_EXPORT bool SKSEPlugin_Query(const SKSE::QueryInterface* skse, SKSE::PluginInfo* info) {
    info->infoVersion = SKSE::PluginInfo::kVersion; info->name = "SneakBeforeStealing";
    info->version = REL::Version{1,1,1,0}.pack();
    const auto v = skse->RuntimeVersion();
    return !skse->IsEditor() && (v == REL::Version{1,5,97,0} || v == REL::Version{1,6,1170,0} || v == REL::Version{1,6,1179,0} || v == REL::Version{1,7,104,0});
}

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    if (skse->IsEditor()) return false;
    const auto version = skse->RuntimeVersion();
    if (version != REL::Version{1,5,97,0} && version != REL::Version{1,6,1170,0} && version != REL::Version{1,6,1179,0} && version != REL::Version{1,7,104,0}) return false;
    auto directory = SKSE::log::log_directory();
    if (!directory) return false;
    auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*directory / "SneakBeforeStealing.log").string(), true);
    spdlog::set_default_logger(std::make_shared<spdlog::logger>("SBS", sink));
    spdlog::set_level(spdlog::level::info); spdlog::flush_on(spdlog::level::info);
    SKSE::Init(skse, false);
    SBS::runtime = version.string(); SBS::ReadConfig();
    SKSE::log::info("SneakBeforeStealing 1.1.1 runtime {} enabled={} language={} warningMode={}", SBS::runtime, SBS::enabled.load(), SBS::language.load(), static_cast<int>(SBS::warningDisplay.Mode()));
    return SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
        if (message->type == SKSE::MessagingInterface::kDataLoaded) { SBS::Install(); SBS::Menu::Register(); }
    });
}






