// SPDX-License-Identifier: MPL-2.0
#include "GameFormat.h"
#include <assert.h>
#include <string.h>
#define M mm_format_marker
#define CHECK(flags, text) assert(strstr(mm_format_candidates(flags),text))
int main(void) {
    CHECK(M("DATA.Xp3")|M("patch.xp3"),"吉里吉里");
    CHECK(M("Startup.Tjs"),"吉里吉里");
    CHECK(M("音声.xp3"),"未検出");
    CHECK(M("arc.nsa")|M("NSCRIPT.DAT"),"NScripter");
    CHECK(M("AdvHD.exe"),"AdvHD");
    CHECK(M("UnityPlayer.DLL"),"Unity");
    CHECK(M("RealLive.exe"),"RealLive");
    CHECK(M("SiglusEngine.exe"),"Siglus");
    CHECK(M("data.xp3")|M("0.txt"),"複数");
    CHECK(M("data.xp3.sig")|M("folder/startup.tjs")|M("game.exe")|M(NULL),"形式不明");
}
