// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace mayu::tjs100 {
// Structural checks for the pinned TJS2 compiler's DATA/OBJS layout. This is
// not an instruction verifier or a trust decision. Only the linked host's
// independently approved scripts may be handed to the interpreter.
class Reader {
    const uint8_t *p;
    size_t left;
public:
    Reader(const uint8_t *data,size_t size) : p(data),left(size) {}
    bool done() const { return left==0; }
    bool tag(const char *s,size_t n=4) {
        if (left<n || std::memcmp(p,s,n)) return false;
        p+=n; left-=n;
        return true;
    }
    bool word(uint32_t& x) {
        if (left<4) return false;
        x=uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24;
        p+=4; left-=4;
        return true;
    }
    bool array(size_t width,uint32_t& count) {
        if (!word(count) || count>left/width) return false;
        const size_t n=(size_t(count)*width+3)&~size_t(3);
        if (n>left) return false;
        p+=n; left-=n;
        return true;
    }
    // DATA and OBJS include their header in the length. A nested TJS2
    // object stores its payload length only.
    bool section(const char *name,Reader& sub,bool payloadOnly=false) {
        uint32_t n;
        if (!tag(name) || !word(n) || (!payloadOnly && n<8)) return false;
        if (!payloadOnly) n-=8;
        if (n>left || n%4) return false;
        sub=Reader(p,n);
        p+=n; left-=n;
        return true;
    }
};

inline bool validContainer(const uint8_t *bytes,size_t size) {
    if (!bytes || size>8u*1024*1024 || size%4) return false;
    Reader file(bytes,size), data(nullptr,0), objects(nullptr,0);
    uint32_t n;
    if (!file.tag("TJS2100",8) || !file.word(n) || n!=size ||
        !file.section("DATA",data) || !file.section("OBJS",objects) || !file.done())
        return false;

    // Indices match the constant types used in the TJS2 variant table.
    uint32_t limits[11]={};
    if (!data.array(1,limits[6]) || !data.array(2,limits[7]) ||
        !data.array(4,limits[8]) || !data.array(8,limits[9]) ||
        !data.array(8,limits[5])) return false;
    for (unsigned type=3;type<=4;++type) {
        if (!data.word(limits[type])) return false;
        for (uint32_t i=0;i<limits[type];++i)
            if (!data.array(type==3 ? 2 : 1,n)) return false;
    }
    uint32_t top,count;
    if (!data.done() || !objects.word(top) || !objects.word(count) || top>=count)
        return false;
    limits[2]=limits[10]=count;
    auto reference=[count](uint32_t i){return i==UINT32_MAX || i<count;};
    for (uint32_t i=0;i<count;++i) {
        Reader obj(nullptr,0);
        if (!objects.section("TJS2",obj,true)) return false;
        uint32_t fields[12];
        for (auto& field:fields) if (!obj.word(field)) return false;
        if (!reference(fields[0]) || fields[1]>=limits[3] || fields[2]>7 ||
            (fields[2]==0)!=(i==top) || !reference(fields[9]) ||
            !reference(fields[10]) || !reference(fields[11])) return false;
        // Source positions, instructions, constant references.
        if (!obj.array(8,n) || !obj.array(2,n) || !n || !obj.word(n)) return false;
        for (uint32_t j=0;j<n;++j) {
            uint32_t pair;
            if (!obj.word(pair)) return false;
            const auto type=pair&0xffffu, index=pair>>16;
            if (type>10 || (type>=2 && (index>0x7fff || index>=limits[type]))) return false;
        }
        // Superclass pointers, then properties installed on the parent.
        if (!obj.array(4,n) || !obj.word(n) || (n && fields[0]==UINT32_MAX)) return false;
        for (uint32_t j=0;j<n;++j) {
            uint32_t key,value;
            if (!obj.word(key) || key>=limits[3] || !obj.word(value) || value>=count)
                return false;
        }
        if (!obj.done()) return false;
    }
    return objects.done();
}
}
