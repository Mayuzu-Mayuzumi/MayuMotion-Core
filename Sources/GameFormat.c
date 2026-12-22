// SPDX-License-Identifier: MPL-2.0
#include "GameFormat.h"
#include <string.h>
#include <strings.h>

enum { XP3=1, NS=2, NSA=4, UNITY=8, SIGLUS=16, REAL=32, ART=64, KIRIKIRI=128 };
unsigned mm_format_marker(const char *name) {
    if (!name || !*name || strpbrk(name,"/\\:")) return 0;
    if (!strcasecmp(name,"startup.tjs") || !strcasecmp(name,"data.xp3")) return KIRIKIRI;
    if (!strcasecmp(name,"nscript.dat") || !strcasecmp(name,"0.txt") ||
        !strcasecmp(name,"00.txt") || !strcasecmp(name,"nscr_sec.dat")) return NS;
    if (!strcasecmp(name,"UnityPlayer.dll")) return UNITY;
    if (!strcasecmp(name,"SiglusEngine.exe")) return SIGLUS;
    if (!strcasecmp(name,"reallive.exe")) return REAL;
    if (!strcasecmp(name,"AdvHD.exe") || !strcasecmp(name,"AdvHD.dll")) return ART;
    const char *ext=strrchr(name,'.');
    if (!ext || ext==name) return 0;
    if (!strcasecmp(ext,".xp3")) return XP3;
    if (!strcasecmp(ext,".nsa") || !strcasecmp(ext,".sar")) return NSA;
    return 0;
}
const char *mm_format_candidates(unsigned mask) {
    if (mask & KIRIKIRI) mask &= ~XP3;
    if (mask & NS) mask &= ~NSA;
    if (mask & (mask-1)) return "複数の形式候補。作品ごとのフォルダを確認してください";
    switch (mask) {
    case NS: return "NScripter系の可能性（未対応）";
    case KIRIKIRI: return "吉里吉里系の候補（起動ファイルまたは基本アーカイブあり）";
    case XP3: return "XP3あり。直下の data.xp3 と startup.tjs は未検出";
    case NSA: return "NScripter系アーカイブの可能性（未対応）";
    case UNITY: return "Unity の候補（未対応）";
    case SIGLUS: return "SiglusEngine の候補（未対応）";
    case REAL: return "RealLive の候補（未対応）";
    case ART: return "AdvHD の候補（未対応）";
    default: return "形式不明。選択したフォルダの階層を確認してください";
    }
}
