#pragma once

#include <windows.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>

// Windows retains menu navigation, cascading submenus and dismissal. Only the item surfaces
// are owner-drawn, and the original strings and state stay attached to their native items.
class CatPopupMenu {
public:
    enum class Icon { None, Payday, Stats, Visibility, Skin, Privacy, Settings, Restart, Quit };

    CatPopupMenu(float dpiScale, bool dark, bool english, int workWidth)
        : scale_(std::max(0.75f, dpiScale)),
          maxWidth_(std::max(px(144), std::min(px(464), workWidth - px(24)))),
          surface_(dark ? RGB(31, 34, 40) : RGB(249, 250, 252)),
          text_(dark ? RGB(240, 242, 247) : RGB(29, 34, 43)),
          muted_(dark ? RGB(163, 174, 190) : RGB(86, 97, 115)),
          hover_(dark ? RGB(55, 68, 87) : RGB(227, 236, 249)),
          divider_(dark ? RGB(64, 72, 84) : RGB(222, 227, 235)),
          accent_(dark ? RGB(170, 199, 250) : RGB(57, 91, 145)) {
        HIGHCONTRASTW highContrast{};
        highContrast.cbSize = sizeof(highContrast);
        if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(highContrast), &highContrast, 0)
            && (highContrast.dwFlags & HCF_HIGHCONTRASTON)) return;

        const wchar_t* face = english ? L"Segoe UI" : L"Microsoft YaHei UI";
        font_ = createFont(15, face);
        smallFont_ = createFont(13, face);
        background_ = CreateSolidBrush(surface_);
    }

    CatPopupMenu(const CatPopupMenu&) = delete;
    CatPopupMenu& operator=(const CatPopupMenu&) = delete;

    ~CatPopupMenu() {
        if (active_ == this) active_ = nullptr;
        if (background_) DeleteObject(background_);
        if (smallFont_) DeleteObject(smallFont_);
        if (font_) DeleteObject(font_);
    }

    template<typename IconForItem>
    void style(HMENU menu, const IconForItem& iconForItem) {
        if (!background_ || !font_ || !smallFont_) return;
        HDC dc = GetDC(nullptr);
        if (!dc) return;
        active_ = this;
        styleItems(menu, iconForItem, dc);
        ReleaseDC(nullptr, dc);
    }

    static bool measure(MEASUREITEMSTRUCT* item) {
        if (!active_ || !item || item->CtlType != ODT_MENU || !item->itemData) return false;
        const auto& row = *reinterpret_cast<const Row*>(item->itemData);
        item->itemWidth = row.width;
        item->itemHeight = active_->px(row.separator ? 10 : row.status ? 30 : 35);
        return true;
    }

    static bool draw(const DRAWITEMSTRUCT* item) {
        if (!active_ || !item || item->CtlType != ODT_MENU || !item->itemData) return false;
        active_->paint(*item, *reinterpret_cast<const Row*>(item->itemData));
        return true;
    }

private:
    struct Row {
        std::wstring label;
        Icon icon;
        UINT width;
        bool status;
        bool separator;
    };

    inline static CatPopupMenu* active_ = nullptr;
    std::deque<Row> rows_; // Stable item-data addresses throughout TrackPopupMenu.
    float scale_;
    int maxWidth_;
    COLORREF surface_, text_, muted_, hover_, divider_, accent_;
    HFONT font_ = nullptr;
    HFONT smallFont_ = nullptr;
    HBRUSH background_ = nullptr;

    int px(float dip) const { return static_cast<int>(std::lround(dip * scale_)); }
    HFONT createFont(int size, const wchar_t* face) const {
        return CreateFontW(-px(size), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_SWISS, face);
    }

    template<typename IconForItem>
    void styleItems(HMENU menu, const IconForItem& iconForItem, HDC dc) {
        MENUINFO surface{};
        surface.cbSize = sizeof(surface);
        surface.fMask = MIM_BACKGROUND;
        surface.hbrBack = background_;
        SetMenuInfo(menu, &surface);

        const int count = GetMenuItemCount(menu);
        for (int position = 0; position < count; ++position) {
            MENUITEMINFOW item{};
            item.cbSize = sizeof(item);
            item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STATE | MIIM_SUBMENU | MIIM_STRING;
            if (!GetMenuItemInfoW(menu, position, TRUE, &item)) continue;

            if (item.hSubMenu) styleItems(item.hSubMenu, iconForItem, dc);
            const bool separator = (item.fType & MFT_SEPARATOR) != 0;
            const bool status = (item.fState & MFS_DISABLED) != 0;
            std::wstring label;
            if (item.cch) {
                label.resize(item.cch + 1);
                MENUITEMINFOW name{};
                name.cbSize = sizeof(name);
                name.fMask = MIIM_STRING;
                name.dwTypeData = label.data();
                name.cch = static_cast<UINT>(label.size());
                if (!GetMenuItemInfoW(menu, position, TRUE, &name)) continue;
                label.resize(name.cch);
            }

            SIZE extent{};
            if (!separator) {
                const HGDIOBJ old = SelectObject(dc, status ? smallFont_ : font_);
                GetTextExtentPoint32W(dc, label.data(), static_cast<int>(label.size()), &extent);
                SelectObject(dc, old);
            }

            const int width = separator ? 0 : std::min(maxWidth_,
                std::max(px(status ? 258 : 192), static_cast<int>(extent.cx) + px(64)));
            rows_.push_back({std::move(label), iconForItem(menu, position, item), static_cast<UINT>(width),
                             status, separator});
            item.fMask = MIIM_FTYPE | MIIM_DATA;
            item.fType |= MFT_OWNERDRAW;
            item.dwItemData = reinterpret_cast<ULONG_PTR>(&rows_.back());
            if (!SetMenuItemInfoW(menu, position, TRUE, &item)) rows_.pop_back();
        }
    }

    static Gdiplus::Color color(COLORREF value) {
        return Gdiplus::Color(255, GetRValue(value), GetGValue(value), GetBValue(value));
    }

    static void addRoundedRect(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float radius) {
        const float d = radius * 2.0f;
        path.AddArc(x, y, d, d, 180, 90);
        path.AddArc(x + w - d, y, d, d, 270, 90);
        path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        path.AddArc(x, y + h - d, d, d, 90, 90);
        path.CloseFigure();
    }

    void paint(const DRAWITEMSTRUCT& item, const Row& row) const {
        const RECT bounds = item.rcItem;
        const int saved = SaveDC(item.hDC);
        if (!saved) return;
        IntersectClipRect(item.hDC, bounds.left, bounds.top, bounds.right, bounds.bottom);
        FillRect(item.hDC, &bounds, background_);
        {
            Gdiplus::Graphics graphics(item.hDC);
            graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const float centerY = (bounds.top + bounds.bottom) * 0.5f;

            if (row.separator) {
                Gdiplus::Pen line(color(divider_), static_cast<float>(px(1)));
                graphics.DrawLine(&line, bounds.left + px(12.0f), static_cast<int>(centerY),
                                  bounds.right - px(12.0f), static_cast<int>(centerY));
            } else {
                if ((item.itemState & ODS_SELECTED) && !row.status) {
                    Gdiplus::GraphicsPath highlight;
                    const int inset = px(4);
                    addRoundedRect(highlight, static_cast<float>(bounds.left + inset),
                                   static_cast<float>(bounds.top + px(2)),
                                   static_cast<float>(bounds.right - bounds.left - 2 * inset),
                                   static_cast<float>(bounds.bottom - bounds.top - px(4)),
                                   static_cast<float>(px(7)));
                    Gdiplus::SolidBrush brush(color(hover_));
                    graphics.FillPath(&brush, &highlight);
                }
                drawIcon(graphics, row.icon, (item.itemState & ODS_CHECKED) != 0,
                         static_cast<float>(bounds.left + px(20)), centerY);
            }
        }
        if (!row.separator) {
            SelectObject(item.hDC, row.status ? smallFont_ : font_);
            SetBkMode(item.hDC, TRANSPARENT);
            SetTextColor(item.hDC, row.status ? muted_ : text_);
            RECT textBounds = bounds;
            textBounds.left += px(36);
            textBounds.right -= px(21); // Windows draws the native submenu arrow in this area.
            DrawTextW(item.hDC, row.label.c_str(), static_cast<int>(row.label.size()), &textBounds,
                      DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
        RestoreDC(item.hDC, saved);
    }

    void drawIcon(Gdiplus::Graphics& graphics, Icon icon, bool checked, float x, float y) const {
        if (icon == Icon::None && !checked) return;
        const auto state = graphics.Save();
        graphics.TranslateTransform(x, y);
        graphics.ScaleTransform(scale_, scale_);
        Gdiplus::Pen stroke(color(checked ? accent_ : muted_), checked ? 1.8f : 1.35f);
        stroke.SetStartCap(Gdiplus::LineCapRound);
        stroke.SetEndCap(Gdiplus::LineCapRound);
        stroke.SetLineJoin(Gdiplus::LineJoinRound);
        switch (icon) {
            case Icon::Payday: {
                Gdiplus::GraphicsPath note;
                addRoundedRect(note, -7, -4.7f, 14, 9.4f, 1.8f);
                graphics.DrawPath(&stroke, &note);
                graphics.DrawEllipse(&stroke, -2.2f, -2.2f, 4.4f, 4.4f);
                break;
            }
            case Icon::Stats:
                graphics.DrawLine(&stroke, -5.0f, 5.0f, -5.0f, 0.0f);
                graphics.DrawLine(&stroke, 0.0f, 5.0f, 0.0f, -5.0f);
                graphics.DrawLine(&stroke, 5.0f, 5.0f, 5.0f, -2.0f);
                break;
            case Icon::Visibility:
                graphics.DrawLine(&stroke, -5.0f, -3.5f, 5.0f, -3.5f);
                graphics.DrawLine(&stroke, -5.0f, 3.5f, 5.0f, 3.5f);
                break;
            case Icon::Skin: {
                const Gdiplus::PointF points[] = {
                    {-6, 1}, {-6, -6}, {-2, -3}, {2, -3}, {6, -6}, {6, 1}, {4, 4}, {-4, 4}
                };
                graphics.DrawPolygon(&stroke, points, ARRAYSIZE(points));
                break;
            }
            case Icon::Privacy: {
                Gdiplus::GraphicsPath base;
                addRoundedRect(base, -5.4f, -0.5f, 10.8f, 6.8f, 1.2f);
                graphics.DrawPath(&stroke, &base);
                graphics.DrawArc(&stroke, -3.2f, -5.8f, 6.4f, 7.0f, 180.0f, 180.0f);
                break;
            }
            case Icon::Settings:
                for (int i = -1; i <= 1; ++i) {
                    const float rowY = 4.0f * i;
                    const float knobX = 3.0f * i;
                    graphics.DrawLine(&stroke, -7.0f, rowY, knobX - 2.0f, rowY);
                    graphics.DrawLine(&stroke, knobX + 2.0f, rowY, 7.0f, rowY);
                    graphics.DrawEllipse(&stroke, knobX - 2.0f, rowY - 2.0f, 4.0f, 4.0f);
                }
                break;
            case Icon::Restart:
                graphics.DrawArc(&stroke, -6.0f, -6.0f, 12.0f, 12.0f, -36.0f, 291.0f);
                graphics.DrawLine(&stroke, -1.0f, -5.8f, -4.0f, -5.8f);
                graphics.DrawLine(&stroke, -1.0f, -5.8f, -2.2f, -8.0f);
                break;
            case Icon::Quit:
                graphics.DrawArc(&stroke, -5.8f, -5.0f, 11.6f, 11.6f, -43.0f, 266.0f);
                graphics.DrawLine(&stroke, 0.0f, -6.2f, 0.0f, 0.5f);
                break;
            case Icon::None:
                graphics.DrawLine(&stroke, -4.3f, 0.4f, -1.0f, 3.6f);
                graphics.DrawLine(&stroke, -1.0f, 3.6f, 5.2f, -3.6f);
                break;
        }
        graphics.Restore(state);
    }
};
