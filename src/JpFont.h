#pragma once
#ifndef NOMINMAX
#define NOMINMAX      // windows.h の min/max マクロが std::min/max と衝突しないように
#endif
#include <cstdint>
#include <unordered_map>
#include <windows.h>

// 日本語の表示用フォント。Windows の GDI で 16x16 ドットの文字を作って(ラスタライズして)、
// その白黒のドット絵を Ui が「立方体のインスタンス」で描画する。
// ひらがな・カタカナ・漢字などの大量の文字を、フォントファイルを同梱せずに扱うために、
// 文字が最初に使われた時にだけ作ってキャッシュする。
struct JpGlyph {
    int      width = 0;                 // 文字の幅 (ドット)。半角 = 8, 全角 = 16
    uint16_t rows[16] = {};             // 各行のドット。最上位ビットが左端
};

class JpFont {
public:
    ~JpFont();
    const JpGlyph& Get(wchar_t ch);     // 文字のドット絵 (初回だけ作る)

private:
    bool Init();
    JpGlyph Rasterize(wchar_t ch);

    std::unordered_map<wchar_t, JpGlyph> cache_;
    HDC      dc_ = nullptr;
    HBITMAP  bitmap_ = nullptr;
    HFONT    font_ = nullptr;
    HGDIOBJ  oldBitmap_ = nullptr, oldFont_ = nullptr;
    uint32_t* bits_ = nullptr;          // 16x16 の作業用ビットマップ (32bit / 上から下)
    bool     initialized_ = false, failed_ = false;
    JpGlyph  blank_;                    // フォントが使えない時に返す空の文字
};

JpFont& GetJpFont();                    // 唯一のインスタンス
