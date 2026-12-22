// SPDX-License-Identifier: MPL-2.0
#include "AuthorizedStartup.hpp"
#include <cassert>
#include <initializer_list>
#include <string>
struct MMVerifiedArchive { int status=0; };
extern "C" int32_t mm_verified_status(const MMVerifiedArchive *p) { return p->status; }
struct Fixture {
    unsigned count=1, flags=0, OrgSize=3, checksum=adler32(1,(const Bytef*)"abc",3);
    unsigned pos=0, opens=0;
    bool truncated=false;
    MMVerifiedArchive* invalidate=nullptr;
    unsigned GetCount(){ return count; }
    std::u16string name=u"startup.tjs";
    std::u16string GetName(unsigned){ return name; }
    unsigned GetInfoFlags(unsigned){ return flags; }
    const Fixture& GetItem(unsigned){ return *this; }
    unsigned GetFileHash(unsigned){ return checksum; }
    struct Stream {
        Fixture& f;
        unsigned GetSize(){ return 3; }
        unsigned Read(uint8_t *dst,unsigned n){
            if (f.invalidate) f.invalidate->status=-18;
            if (f.truncated || !n) return 0;
            *dst="abc"[f.pos++]; return 1;
        }
    };
    Stream* CreateStreamByIndex(unsigned){ ++opens; return new Stream{*this}; }
};
int main(){
    using R=mayu::StartupResult;
    MMVerifiedArchive a,b;
    MMVerifiedArchive* set[]={&a,&b};
    unsigned calls=0;
    auto run=[&](Fixture& f, mayu::PlaybackCheck check=nullptr){
        return mayu::readStartup(f,set,2,[&](const uint8_t *p,size_t n){
            ++calls; return n==3 && p[0]=='a' && p[1]=='b' && p[2]=='c';
        },check);
    };
    Fixture f;
    f.count=0; assert(run(f)==R::missing);
    f.count=2; assert(run(f)==R::ambiguous);
    for (unsigned bit=0; bit<32; ++bit) {
        f={}; f.flags=1u<<bit;
        assert(run(f)==(bit==31 ? R::protectedMember : R::unsupported));
        assert(f.opens==0 && calls==0);
    }
    f={}; f.flags=0xffffffffu;
    assert(run(f)==R::unsupported && f.opens==0 && calls==0);
    auto allowed=[](MMVerifiedArchive *const *h,size_t n,unsigned i){
        return int(n==2 && h[0] && h[1] && i==0);
    };
    assert(run(f,allowed)==R::unsupported && !f.opens);
    f={}; f.flags=1u<<31;
    for(auto check : {+[](MMVerifiedArchive *const*,size_t,unsigned){return 0;},
                      +[](MMVerifiedArchive *const*,size_t,unsigned){return 2;}})
        assert(run(f,check)==R::protectedMember && !f.opens);
    assert(run(f,[](MMVerifiedArchive *const *h,size_t,unsigned){
        h[1]->status=-18; return 1;
    })==R::inputFailed && !f.opens);
    b.status=0;
    ++f.checksum;
    assert(run(f,allowed)==R::checksumMismatch && calls==0);
    f={}; f.flags=1u<<31;
    assert(run(f,allowed)==R::ok && calls==1);
    calls=0;
    f={}; f.OrgSize=9000000; assert(run(f)==R::invalidSize);
    f={}; f.truncated=true; assert(run(f)==R::readFailed);
    f={}; f.checksum++; assert(run(f)==R::checksumMismatch);
    f={}; f.invalidate=&b; assert(run(f)==R::inputFailed);
    f={}; assert(run(f)==R::inputFailed && calls==0);
    b.status=0;
    f={}; assert(run(f)==R::ok && calls==1);
    f={};
    assert(mayu::readStartup(f,set,2,[](auto,auto)->bool{throw 1;})==R::executionFailed);

    Fixture init;
    unsigned executed=0;
    auto dependency=[&](mayu::PlaybackCheck permit=nullptr){
        return mayu::readBootScript(mayu::BootScript::systemInitialize,init,set,2,
            [&](const uint8_t*,size_t){ ++executed; return true; },permit);
    };
    assert(dependency()==R::missing);
    init.name=u"initialize.tjs";
    assert(dependency()==R::missing);
    init.name=u"system/initialize.tjs";
    assert(run(init)==R::missing);
    init.count=2;
    assert(dependency()==R::ambiguous);
    init.count=1; init.flags=1u<<31;
    assert(dependency()==R::protectedMember && !init.opens);
    ++init.checksum;
    assert(dependency(allowed)==R::checksumMismatch && !executed);
    --init.checksum; init.pos=0;
    f={};
    assert(mayu::readStartup(f,set,2,[&](auto,size_t){
        return dependency(allowed)==R::ok;
    })==R::ok && executed==1);

    Fixture mod;
    auto config=[&](mayu::BootScript member,mayu::PlaybackCheck permit=nullptr) {
        return mayu::readBootScript(member,mod,set,2,
            [&](const uint8_t*,size_t){ ++executed; return true; },permit);
    };
    using Script=mayu::BootScript;
    mod.name=u"config.tjs";
    assert(config(Script::config)==R::missing);
    mod.name=u"system/config.tjs";
    assert(config(Script::count)==R::unsupported);
    assert(config(Script::systemInitialize)==R::missing);
    mod.flags=1u<<31;
    assert(config(Script::config)==R::protectedMember && !mod.opens);
    ++mod.checksum;
    assert(config(Script::config,allowed)==R::checksumMismatch && executed==1);
    mod.pos=0; --mod.checksum;
    assert(config(Script::config,allowed)==R::ok && executed==2);
}
