#pragma once

// 表示言語と、画面に出す文字列の取得。
//   文字列は LocStrings.inc に「ID, 英語, 日本語」で並べてあり、Tr(Str::ID) で今の言語の文字列を得る。
//   英語の時は ASCII の 5x7 ドット文字、日本語の時は Windows のフォントから作ったドット文字で描画する (Ui / JpFont)。

enum class Language { English, Japanese, Count };

enum class Str {
#define X(id, en, ja) id,
#include "LocStrings.inc"
#undef X
    Count
};

const wchar_t* Tr(Str id);              // 今の言語の文字列
void     SetLanguage(Language lang);
Language GetLanguage();
