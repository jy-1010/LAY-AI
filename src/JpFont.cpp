#include "JpFont.h"
#include "Config.h"
#include <cstring>

#pragma comment(lib, "gdi32.lib")

namespace {

constexpr int kCell = cfg::ui::kJpCellDots;        // 作業用ビットマップの一辺 (ドット)
constexpr int kHalfWidth = kCell / 2;              // 半角の幅
constexpr int kLitThreshold = 127;                 // これより明るい画素を「点灯」とみなす (0..255)
constexpr uint32_t kChannelMask = 0xFF;            // 画素の1チャンネル (青) を取り出す

} // namespace

JpFont& GetJpFont()
{
    static JpFont font;
    return font;
}

JpFont::~JpFont()
{
    if (dc_) {
        if (oldFont_)   SelectObject(dc_, oldFont_);
        if (oldBitmap_) SelectObject(dc_, oldBitmap_);
        if (font_)      DeleteObject(font_);
        if (bitmap_)    DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
}

// GDI の準備: 16x16 のビットマップと、日本語が出せる等幅フォント
bool JpFont::Init()
{
    initialized_ = true;
    dc_ = CreateCompatibleDC(nullptr);
    if (!dc_) { failed_ = true; return false; }

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = kCell;
    bi.bmiHeader.biHeight      = -kCell;           // マイナス = 上から下の並び
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    bitmap_ = CreateDIBSection(dc_, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&bits_), nullptr, 0);
    if (!bitmap_ || !bits_) { failed_ = true; return false; }
    oldBitmap_ = SelectObject(dc_, bitmap_);

    // アンチエイリアスなしで作ると、小さい文字でもくっきりしたドット絵になる。
    // MS ゴシックは小さいサイズ用のビットマップ文字を持っているので読みやすい (無ければ代わりの日本語フォントになる)
    font_ = CreateFontW(-kCell, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
                        FIXED_PITCH | FF_MODERN, L"MS Gothic");
    if (!font_) { failed_ = true; return false; }
    oldFont_ = SelectObject(dc_, font_);

    SetTextColor(dc_, RGB(255, 255, 255));            // 黒地に白い文字
    SetBkColor(dc_, RGB(0, 0, 0));
    SetBkMode(dc_, OPAQUE);
    SetTextAlign(dc_, TA_LEFT | TA_TOP);
    return true;
}

// 1文字を描いて、点灯した画素をビットにする
JpGlyph JpFont::Rasterize(wchar_t ch)
{
    JpGlyph g;
    RECT rc = { 0, 0, kCell, kCell };
    ExtTextOutW(dc_, 0, 0, ETO_OPAQUE, &rc, &ch, 1, nullptr);   // 背景を黒で塗りつぶしてから文字を描く

    SIZE size = {};
    GetTextExtentPoint32W(dc_, &ch, 1, &size);
    g.width = (size.cx <= kHalfWidth) ? kHalfWidth : kCell;    // 半角 (8) か 全角 (16) に揃える

    for (int y = 0; y < kCell; ++y)
        for (int x = 0; x < g.width; ++x)
            if ((bits_[y * kCell + x] & kChannelMask) > (uint32_t)kLitThreshold)
                g.rows[y] |= (uint16_t)(1u << (kCell - 1 - x));
    return g;
}

const JpGlyph& JpFont::Get(wchar_t ch)
{
    auto it = cache_.find(ch);
    if (it != cache_.end()) return it->second;

    if (!initialized_) Init();
    if (failed_) {                                   // フォントが使えなければ、空白として扱う
        blank_.width = (ch < 0x80) ? kHalfWidth : kCell;
        return blank_;
    }
    return cache_.emplace(ch, Rasterize(ch)).first->second;
}
