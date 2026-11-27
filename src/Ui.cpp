#include "Ui.h"
#include "Loc.h"
#include "JpFont.h"
#include <cctype>
#include <cstring>
#include <cwchar>

using namespace DirectX;
namespace ui = cfg::ui;

namespace {

// 英語用: 5x7 ドット文字。row[] の各要素が1行で、下位5bitが左→右のドット (1 = 点灯)
struct Glyph { char c; uint8_t row[ui::kGlyphRows]; };

const Glyph kGlyphs[] = {
    {'A',{0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'B',{0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110}},
    {'C',{0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110}},
    {'D',{0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b11110}},
    {'E',{0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111}},
    {'F',{0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000}},
    {'G',{0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01111}},
    {'H',{0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'I',{0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'J',{0b00111,0b00010,0b00010,0b00010,0b00010,0b10010,0b01100}},
    {'K',{0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001}},
    {'L',{0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111}},
    {'M',{0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001}},
    {'N',{0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001}},
    {'O',{0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'P',{0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000}},
    {'Q',{0b01110,0b10001,0b10001,0b10001,0b10101,0b10010,0b01101}},
    {'R',{0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001}},
    {'S',{0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110}},
    {'T',{0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100}},
    {'U',{0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'V',{0b10001,0b10001,0b10001,0b10001,0b10001,0b01010,0b00100}},
    {'W',{0b10001,0b10001,0b10001,0b10101,0b10101,0b10101,0b01010}},
    {'X',{0b10001,0b10001,0b01010,0b00100,0b01010,0b10001,0b10001}},
    {'Y',{0b10001,0b10001,0b01010,0b00100,0b00100,0b00100,0b00100}},
    {'Z',{0b11111,0b00001,0b00010,0b00100,0b01000,0b10000,0b11111}},
    {'0',{0b01110,0b10001,0b10011,0b10101,0b11001,0b10001,0b01110}},
    {'1',{0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'2',{0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111}},
    {'3',{0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110}},
    {'4',{0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010}},
    {'5',{0b11111,0b10000,0b11110,0b00001,0b00001,0b10001,0b01110}},
    {'6',{0b00110,0b01000,0b10000,0b11110,0b10001,0b10001,0b01110}},
    {'7',{0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000}},
    {'8',{0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110}},
    {'9',{0b01110,0b10001,0b10001,0b01111,0b00001,0b00010,0b01100}},
    {'.',{0,0,0,0,0,0b01100,0b01100}},
    {':',{0,0b00100,0b00100,0,0b00100,0b00100,0}},
    {'/',{0b00001,0b00010,0b00010,0b00100,0b01000,0b01000,0b10000}},
    {'-',{0,0,0,0b11111,0,0,0}},
    {'!',{0b00100,0b00100,0b00100,0b00100,0b00100,0,0b00100}},
    {'>',{0b10000,0b01000,0b00100,0b00010,0b00100,0b01000,0b10000}},
    {'<',{0b00001,0b00010,0b00100,0b01000,0b00100,0b00010,0b00001}},
    {'%',{0b11001,0b11010,0b00010,0b00100,0b01000,0b01011,0b10011}},
    {'+',{0,0b00100,0b00100,0b11111,0b00100,0b00100,0}},
    {'(',{0b00010,0b00100,0b01000,0b01000,0b01000,0b00100,0b00010}},
    {')',{0b01000,0b00100,0b00010,0b00010,0b00010,0b00100,0b01000}},
    {',',{0,0,0,0,0b01100,0b00100,0b01000}},
};

// 文字 c のグリフを探す。空白・未対応文字は nullptr (何も描かない)
const Glyph* FindGlyph(wchar_t c)
{
    if (c >= 0x80) return nullptr;                       // 英語用のドット文字は ASCII だけ
    const char u = (char)toupper((unsigned char)c);      // 小文字は大文字として描く
    for (const Glyph& g : kGlyphs) if (g.c == u) return &g;
    return nullptr;
}

// ASCII の文字列を wchar_t に広げる (キー名などをそのまま渡せるように)
std::wstring Widen(const char* s)
{
    std::wstring w;
    for (; *s; ++s) w.push_back((wchar_t)(unsigned char)*s);
    return w;
}

bool IsJapanese() { return GetLanguage() == Language::Japanese; }

} // namespace

// 画面座標 (左上原点) の矩形 → 単位立方体を拡大して置く
void Ui::Rect(Renderer& r, float x, float y, float w, float h, const XMFLOAT4& c, float z) const
{
    // 正射影は Y が上向きなので、上原点の y を h_ から引いて変換する
    XMMATRIX m = XMMatrixScaling(w, h, ui::kRectThickness)
               * XMMatrixTranslation(x + w * cfg::kHalf, h_ - (y + h * cfg::kHalf), z);
    r.Submit(cube_, m, c);
}

// ---------------------------------------------------------------------------
// 幅
// ---------------------------------------------------------------------------
float Ui::TextWidth(const wchar_t* s, float pixel) const
{
    const size_t n = wcslen(s);
    if (n == 0) return 0.0f;
    if (!IsJapanese())    // 文字数 × 送り幅 - 最後の字間
        return (float)(n * ui::kGlyphAdvance - (ui::kGlyphAdvance - ui::kGlyphCols)) * pixel;

    const float dot = pixel * ui::kJpDotScale;
    float dots = 0.0f;
    JpFont& font = GetJpFont();
    for (const wchar_t* p = s; *p; ++p) dots += (float)font.Get(*p).width;
    return dots * dot;
}
float Ui::TextWidth(const char* s, float pixel) const { return TextWidth(Widen(s).c_str(), pixel); }

float Ui::MarkerWidth(float pixel) const
{
    return TextWidth(L"> ", pixel);
}

// ---------------------------------------------------------------------------
// 描画
// ---------------------------------------------------------------------------
void Ui::Text(Renderer& r, const wchar_t* s, float x, float y, float pixel, const XMFLOAT4& c) const
{
    if (IsJapanese()) TextJapanese(r, s, x, y, pixel, c);
    else              TextEnglish(r, s, x, y, pixel, c);
}
void Ui::Text(Renderer& r, const char* s, float x, float y, float pixel, const XMFLOAT4& c) const
{
    Text(r, Widen(s).c_str(), x, y, pixel, c);
}

void Ui::TextCenter(Renderer& r, const wchar_t* s, float y, float pixel, const XMFLOAT4& c) const
{
    Text(r, s, (w_ - TextWidth(s, pixel)) * cfg::kHalf, y, pixel, c);
}
void Ui::TextCenter(Renderer& r, const char* s, float y, float pixel, const XMFLOAT4& c) const
{
    TextCenter(r, Widen(s).c_str(), y, pixel, c);
}

// 英語: 5x7 のドット文字。1ドット = 立方体1個。影 (奥) → 本体 (手前) の順に描く
void Ui::TextEnglish(Renderer& r, const wchar_t* s, float x, float y, float pixel, const XMFLOAT4& c) const
{
    const XMFLOAT4 shadow(0.0f, 0.0f, 0.0f, ui::kShadowAlpha * c.w);
    const float off  = pixel * ui::kShadowOffset;        // 影のずれ
    const float size = pixel * ui::kPixelFill;            // 1ドットの大きさ (隙間を少し空ける)

    for (int pass = 0; pass < 2; ++pass) {                // pass 0 = 影, pass 1 = 本体
        float cx = x;                                     // 現在の文字の左端
        for (const wchar_t* ch = s; *ch; ++ch, cx += ui::kGlyphAdvance * pixel) {
            const Glyph* g = FindGlyph(*ch);
            if (!g) continue;
            for (int row = 0; row < ui::kGlyphRows; ++row)
            for (int col = 0; col < ui::kGlyphCols; ++col) {
                if (!((g->row[row] >> (ui::kGlyphCols - 1 - col)) & 1)) continue;   // 左端の列が最上位ビット
                if (pass == 0) Rect(r, cx + col * pixel + off, y + row * pixel + off, size, size, shadow, ui::kZShadow);
                else           Rect(r, cx + col * pixel,       y + row * pixel,       size, size, c,      ui::kZText);
            }
        }
    }
}

// 日本語: 16x16 のドット文字。横に連なったドットは 1個の長方形にまとめて、立方体の数を減らす
void Ui::TextJapanese(Renderer& r, const wchar_t* s, float x, float y, float pixel, const XMFLOAT4& c) const
{
    const XMFLOAT4 shadow(0.0f, 0.0f, 0.0f, ui::kShadowAlpha * c.w);
    const float dot = pixel * ui::kJpDotScale;            // 1ドットの大きさ
    const float off = pixel * ui::kShadowOffset;
    JpFont& font = GetJpFont();

    for (int pass = 0; pass < 2; ++pass) {                // pass 0 = 影, pass 1 = 本体
        const XMFLOAT4& color = (pass == 0) ? shadow : c;
        const float z = (pass == 0) ? ui::kZShadow : ui::kZText;
        const float shift = (pass == 0) ? off : 0.0f;
        float cx = x;                                     // 現在の文字の左端
        for (const wchar_t* ch = s; *ch; ++ch) {
            const JpGlyph& g = font.Get(*ch);
            for (int row = 0; row < ui::kJpCellDots; ++row) {
                const uint16_t bits = g.rows[row];
                int col = 0;
                while (col < g.width) {
                    if (!((bits >> (ui::kJpCellDots - 1 - col)) & 1)) { ++col; continue; }
                    const int start = col;                // 点灯した画素の連なり (ラン) を探す
                    while (col < g.width && ((bits >> (ui::kJpCellDots - 1 - col)) & 1)) ++col;
                    Rect(r, cx + (float)start * dot + shift, y + (float)row * dot + shift,
                         (float)(col - start) * dot, dot, color, z);
                }
            }
            cx += (float)g.width * dot;
        }
    }
}
