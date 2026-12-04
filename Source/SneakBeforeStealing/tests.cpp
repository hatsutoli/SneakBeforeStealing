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

// Exercises the actual settings renderer, INI IO and warning dispatcher without initializing Skyrim.
#include "src/main.cpp"
#include <iostream>
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error("CHECK failed at line " + std::to_string(__LINE__) + ": " #x); } while (false)
struct FakeUI {
    std::vector<std::function<void()>> tasks;
    std::vector<std::string> boxes, notifications;
    std::uint64_t now{};
    bool available{true}, modal{};
    void Drain() { auto current = std::move(tasks); tasks.clear(); for (auto& task : current) task(); }
};
struct FakeBackend {
    FakeUI* ui;
    void Enqueue(std::function<void()> task) const { ui->tasks.push_back(std::move(task)); }
    bool Available() const { return ui->available; }
    bool HasMessageBox() const { return ui->modal; }
    std::uint64_t NowMilliseconds() const { return ui->now; }
    void ShowMessageBox(const char* text) const { ui->boxes.emplace_back(text); }
    void ShowNotification(const char* text) const { ui->notifications.emplace_back(text); }
};
void WarningTests() {
    std::atomic_bool active{true}; std::atomic_int language{0};
    SBS::WarningDisplay display(active, language); FakeUI ui; FakeBackend backend{&ui};
    CHECK(display.Mode() == SBS::WarningMode::MessageBox);
    for (int i=0; i<100; ++i) display.Queue(backend);
    CHECK(ui.tasks.size() == 1); ui.Drain();
    CHECK(ui.boxes.size() == 1 && ui.boxes.back() == "You must be sneaking before you can steal.");
    display.Queue(backend); language=1; ui.Drain();
    CHECK(ui.boxes.back() == "盗むには、先に潜行状態になってください。");
    ui.modal=true; display.Queue(backend); ui.Drain(); CHECK(ui.boxes.size()==2); ui.modal=false;
    display.SetMode(1);
    display.Queue(backend); ui.Drain(); CHECK(ui.notifications.size()==1);
    ui.now=999; display.Queue(backend); ui.Drain(); CHECK(ui.notifications.size()==1);
    ui.now=1000; display.Queue(backend); ui.Drain(); CHECK(ui.notifications.size()==2);
    CHECK(ui.notifications.back()==SBS::WarningText(1));
    // Changing to Off cancels an already queued warning without disabling the restriction.
    display.SetMode(0); display.Queue(backend); display.SetMode(2); ui.Drain();
    CHECK(active && ui.boxes.size()==2);
    display.Queue(backend); CHECK(ui.tasks.empty());
    display.SetMode(0); display.Queue(backend); active=false; ui.Drain(); CHECK(ui.boxes.size()==2);
    display.Queue(backend); CHECK(ui.tasks.empty()); active=true;
    display.Queue(backend); display.SetMode(1); ui.now=2000; ui.Drain();
    CHECK(ui.notifications.size()==3 && ui.boxes.size()==2);
    display.SetMode(0); ui.available=false; display.Queue(backend); ui.Drain();
    ui.available=true; display.Queue(backend); ui.Drain(); CHECK(ui.boxes.size()==3);
    display.SetMode(-1); CHECK(display.Mode()==SBS::WarningMode::MessageBox);
    display.SetMode(99); CHECK(display.Mode()==SBS::WarningMode::MessageBox);
    std::cout << "PASS warning modes, language, coalescing, cooldown, modal guard and queued-setting changes\n";
}

int requestedMode=-1, requestedLanguage=-1, requestedActive=-1;
std::vector<std::string> rendered;
void Text(const char* text,const char*) { rendered.emplace_back(text); }
void Nothing() {}
void Width(float) {}
void Room(SBS::Menu::Vec2* out) { *out={400.0f,800.0f}; }
float FontSize() { return 18.0f; }
bool Checkbox(const char*,bool* value) {
    if(requestedActive<0) return false; *value=requestedActive!=0; requestedActive=-1; return true;
}
bool Combo(const char* label,int* value,const char* const* items,int count,int) {
    int* requested = std::strcmp(label,"###WarningMode")==0 ? &requestedMode : &requestedLanguage;
    for(int i=0;i<count;++i) rendered.emplace_back(items[i]);
    if(*requested<0) return false; *value=*requested; *requested=-1; return true;
}
void SettingsTests() {
    const auto original=std::filesystem::current_path();
    const auto root=original / "work" / "test-1.1.2-data";
    std::filesystem::create_directories(root / "Data/SKSE/Plugins");
    std::filesystem::current_path(root);
    const auto ini=root / "Data/SKSE/Plugins/SneakBeforeStealing.ini";
    // The 1.0.0 config has no WarningMode key: preserve its choices and default to MessageBox.
    { std::ofstream out(ini); out << "[General]\nEnabled=0\nLanguage=0\n"; }
    SBS::ReadConfig();
    CHECK(!SBS::enabled && SBS::language==0 && SBS::warningDisplay.Mode()==SBS::WarningMode::MessageBox);
    SBS::Menu::text=Text; SBS::Menu::check=Checkbox; SBS::Menu::combo=Combo;
    SBS::Menu::separator=Nothing; SBS::Menu::spacing=Nothing; SBS::Menu::popWrap=Nothing;
    SBS::Menu::width=Width; SBS::Menu::wrap=Width; SBS::Menu::available=Room; SBS::Menu::fontSize=FontSize;
    requestedActive=1; requestedLanguage=1; requestedMode=1;
    SBS::Menu::Render(); CHECK(SBS::saved);
    CHECK(SBS::enabled && SBS::language==1 && SBS::warningDisplay.Mode()==SBS::WarningMode::Notification);
    CHECK(std::ranges::find(rendered,"左上の通知")!=rendered.end());
    SBS::enabled=false; SBS::language=0; SBS::warningDisplay.SetMode(2);
    SBS::ReadConfig();
    CHECK(SBS::enabled && SBS::language==1 && SBS::warningDisplay.Mode()==SBS::WarningMode::Notification);
    requestedLanguage=0; requestedMode=2; SBS::Menu::Render(); CHECK(SBS::saved);
    CHECK(SBS::enabled && SBS::warningDisplay.Mode()==SBS::WarningMode::Off);
    CHECK(std::ranges::find(rendered,"Top-left notification")!=rendered.end());
    SBS::warningDisplay.SetMode(0); SBS::ReadConfig();
    CHECK(SBS::language==0 && SBS::warningDisplay.Mode()==SBS::WarningMode::Off);
    requestedActive=0; requestedMode=0; SBS::Menu::Render(); SBS::ReadConfig();
    CHECK(!SBS::enabled && SBS::warningDisplay.Mode()==SBS::WarningMode::MessageBox);
    CHECK(GetPrivateProfileIntW(L"General",L"WarningMode",99,ini.c_str())==0);
    { std::ofstream out(ini); out << "[General]\nEnabled=1\nLanguage=1\nWarningMode=99\n"; }
    SBS::ReadConfig(); CHECK(SBS::warningDisplay.Mode()==SBS::WarningMode::MessageBox);
    std::filesystem::current_path(original);
    std::cout << "PASS old-INI migration, actual SMF renderer controls, EN/JA choices, save/reload and invalid-mode fallback\n";
}
void RuntimeTests() {
    CHECK(SBS::RuntimeSupport::Supports(REL::Version::unpack(0x010649B1u)));
    CHECK(!SBS::RuntimeSupport::Supports(REL::Version::unpack(0x010649B0u)));
    CHECK(!SBS::RuntimeSupport::Supports(REL::Version::unpack(0x010649B2u)));
    CHECK(SBS::RuntimeSupport::Supports(REL::Version{1,5,97,0}));
    CHECK(SBS::RuntimeSupport::Supports(REL::Version{1,6,1170,0}));
    CHECK(SBS::RuntimeSupport::Supports(REL::Version{1,7,104,0}));
    CHECK(!SBS::RuntimeSupport::Supports(REL::Version{1,6,1170,1}));
    CHECK(!SBS::RuntimeSupport::Supports(REL::Version{1,6,659,1}));
    CHECK(!SBS::RuntimeSupport::Supports(REL::Version{1,7,104,1}));
    std::cout << "PASS production Query/Load shared predicate: GOG store=1 accepted; wrong store markers rejected\n";
}
int main() {
    try { RuntimeTests(); WarningTests(); SettingsTests(); std::cout << "PASS all 1.1.2 regression tests (no game initialized)\n"; return 0; }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}


