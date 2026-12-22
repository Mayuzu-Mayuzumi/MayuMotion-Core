// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace mayu {
// Metadata only. The host supplies already approved virtual names relative
// to the executable directory. Nothing here can mount, open or execute them.
class BootPaths {
    using Name=std::u16string;
    std::unordered_set<Name> files;
    std::vector<Name> paths;
    Name project;
    static Name canonical(Name s,bool directory) {
        if (s.empty() || s.size()>1024) return {};
        if (s.compare(0,root.size(),root)==0) s.erase(0,root.size());
        if (s.size()>1024-root.size()) return {};
        bool archive=false;
        size_t start=0;
        for (size_t i=0;i<s.size();++i) {
            auto& c=s[i];
            if (c<32 || c==u':') return {};
            if (c>=u'A' && c<=u'Z') c+=32;
            if (c==u'\\') c=u'/';
            if (c!=u'/' && c!=u'>') continue;
            if (c==u'>') {
                if (archive || start) return {};
                archive=true;
            }
            if (i==start || s.substr(start,i-start)==u"." || s.substr(start,i-start)==u"..") return {};
            start=i+1;
        }
        if (directory!=(start==s.size()) || s.substr(start)==u"." || s.substr(start)==u"..") return {};
        return s;
    }
    Name location(const Name& s,bool directory) const {
        auto key=canonical(s,directory);
        if (key.empty()) return {};
        if (s.compare(0,root.size(),root)==0) return key;
        if (key.find(u'>')!=Name::npos) return {};
        return project+key;
    }
public:
    static inline const Name root=u"file://./project/";
    explicit BootPaths(const Name& archive,const std::vector<Name>& names) {
        for (const auto& n:names) {
            auto k=canonical(n,false);
            if (k.empty() || !files.insert(k).second) throw std::invalid_argument("invalid virtual catalog");
        }
        auto key=canonical(archive,false);
        if (!files.count(key) || key.find_first_of(u"/>")!=Name::npos)
            throw std::invalid_argument("missing project archive");
        project=key+u">";
        for (const auto& n:files) {
            auto i=n.find(u'>');
            if (i!=Name::npos && !files.count(n.substr(0,i)))
                throw std::invalid_argument("missing virtual archive");
        }
    }
    bool update(const Name& path,bool add) {
        auto key=location(path,true);
        if (key.empty()) return false;
        auto i=std::find(paths.begin(),paths.end(),key);
        if (i!=paths.end()) paths.erase(i);
        if (add) {
            if (paths.size()>=256) return false;
            paths.push_back(key);
        }
        return true;
    }
    // Use exactly the same winning path as getPlacedPath. A different
    // archive or a loose file must not redirect execution to the primary.
    Name projectMember(const Name& s) const {
        auto path=placed(s);
        auto prefix=root+project;
        return path.compare(0,prefix.size(),prefix)==0 ? path.substr(prefix.size()) : Name{};
    }
    Name placed(const Name& s) const {
        auto key=location(s,false);
        if (key.empty()) return {};
        if (files.count(key)) return root+key;
        if (s.find_first_of(u"/\\>")!=Name::npos) return {};
        auto leaf=key.substr(project.size());
        for (auto i=paths.rbegin();i!=paths.rend();++i)
            if (files.count(*i+leaf)) return root+*i+leaf;
        return {};
    }
};
}
