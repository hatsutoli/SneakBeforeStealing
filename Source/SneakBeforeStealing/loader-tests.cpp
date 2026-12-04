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

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
struct Interface { std::uint32_t skse,runtime,editorVersion,editor; void* functions[4]{}; };
struct Info { std::uint32_t infoVersion; const char* name; std::uint32_t version; };
constexpr std::uint32_t Pack(unsigned a,unsigned b,unsigned c,unsigned store=0) { return a<<24|b<<16|c<<4|store; }
int main(int argc,char** argv) {
    if(argc!=2)return 2;
    HMODULE module=LoadLibraryA(argv[1]);
    if(!module){std::printf("LoadLibrary failed: %lu\n",GetLastError());return 1;}
    auto query=reinterpret_cast<bool(*)(const Interface*,Info*)>(GetProcAddress(module,"SKSEPlugin_Query"));
    auto load=reinterpret_cast<bool(*)(const Interface*)>(GetProcAddress(module,"SKSEPlugin_Load"));
    auto data=reinterpret_cast<const unsigned char*>(GetProcAddress(module,"SKSEPlugin_Version"));
    if(!query||!load||!data)return 1;
    const auto flags=*reinterpret_cast<const std::uint32_t*>(data+0x308);
    const auto versions=reinterpret_cast<const std::uint32_t*>(data+0x30c);
    if(flags!=0||*reinterpret_cast<const std::uint32_t*>(data)!=1)return 1;
    std::printf("Manifest:"); for(int i=0;i<16&&versions[i];++i)std::printf(" %08X",versions[i]); std::puts("");
    struct Case { unsigned minor,revision,store; bool expected; } cases[]{
        {5,97,0,true},{6,1170,0,true},{6,1179,1,true},{7,104,0,true},
        {6,1179,0,false},{6,1179,2,false},{6,1170,1,false},{7,104,1,false},
        {6,659,1,false},{6,1180,1,false},{6,640,0,false},{7,105,0,false},{4,15,0,false}
    };
    for(auto test:cases) {
        const auto packed=Pack(1,test.minor,test.revision,test.store);
        bool manifestAccepted=false;
        // SKSE's exact-list scan path: compares the complete packed value, including store.
        for(int i=0;i<16&&versions[i];++i)manifestAccepted|=versions[i]==packed;
        Interface fake{Pack(2,2,6),packed,0,0}; Info info{};
        const bool queryAccepted=query(&fake,&info);
        if(manifestAccepted!=test.expected||queryAccepted!=test.expected||info.version!=Pack(1,1,2)||std::strcmp(info.name,"SneakBeforeStealing")) {
            std::printf("FAIL %08X expected=%d manifest=%d Query=%d\n",packed,test.expected,manifestAccepted,queryAccepted);return 1;
        }
        if(!test.expected&&load(&fake))return 1;
        fake.editor=1;
        if(query(&fake,&info)||load(&fake))return 1;
        std::printf("PASS 1.%u.%u store=%u: manifest=%s Query=%s; editor rejected\n",test.minor,test.revision,test.store,manifestAccepted?"accept":"reject",queryAccepted?"accept":"reject");
    }
    FreeLibrary(module);
    std::puts("PASS Windows DLL loading, SKSE exact-list scan, Query and unsupported/editor Load rejection");
    return 0;
}
