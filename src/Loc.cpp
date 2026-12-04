#include "Loc.h"
#include <cstddef>

namespace {

Language g_language = Language::Japanese;       // 既定は日本語 (Settings の読み込み後に上書きされる)

struct Entry { const wchar_t* text[(int)Language::Count]; };   // [言語] の順 (英語, 日本語)

const Entry kEntries[] = {
#define X(id, en, ja) { { en, ja } },
#include "LocStrings.inc"
#undef X
};

static_assert(sizeof(kEntries) / sizeof(kEntries[0]) == (size_t)Str::Count, "文字列の表と Str の数が合っていない");

} // namespace

const wchar_t* Tr(Str id)
{
    return kEntries[(int)id].text[(int)g_language];
}

void SetLanguage(Language lang)
{
    if (lang == Language::English || lang == Language::Japanese) g_language = lang;
}

Language GetLanguage()
{
    return g_language;
}
