#pragma once

#include <windows.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>

// Owner-drawn native Win32 popup menu with warm-white surface, deep-slate copy,
// CXMT Blue selection/pressed/submenu states, and a cohesive top info card for
// Year-End Bonus, Payday, and Today's stats. Native keyboard navigation, cascading
// submenus, and dismissal remain fully handled by Windows.
class CatPopupMenu {
public:
    enum class Icon { None, Bonus, Payday, Stats, Visibility, Skin, Privacy, Settings, Restart, Quit };

    CatPopupMenu(float dpiScale, bool dark, bool english, int workWidth)
        : scale_(std::max(0.85f, dpiScale)),
          maxWidth_(std::max(px(180), std::min(px(468), workWidth - px(24)))),
          surface_(dark ? RGB(36, 38, 44) : RGB(251, 249, 245)),
          infoCard_(dark ? RGB(45, 48, 56) : RGB(242, 239, 233)),
          infoBorder_(dark ? RGB(62, 66, 78) : RGB(228, 223, 214)),
          text_(dark ? RGB(242, 240, 236) : RGB(35, 39, 47)),
          headerText_(dark ? RGB(196, 202, 212) : RGB(82, 88, 102)),
          muted_(dark ? RGB(154, 161, 173) : RGB(114, 120, 132)),
          hover_(dark ? RGB(44, 59, 84) : RGB(230, 239, 252)),
          pressed_(dark ? RGB(57, 78, 112) : RGB(209, 226, 250)),
          submenuOpen_(dark ? RGB(50, 68, 98) : RGB(220, 234, 252)),
          divider_(dark ? RGB(58, 62, 73) : RGB(229, 224, 216)),
          accent_(dark ? RGB(91, 150, 247) : RGB(29, 86, 184)),
          accentText_(dark ? RGB(214, 230, 255) : RGB(22, 63, 138)),
          danger_(dark ? RGB(248, 132, 132) : RGB(190, 48, 52)),
          dangerHover_(dark ? RGB(74, 42, 46) : RGB(252, 236, 236)) {
        HIGHCONTRASTW highContrast{};
        highContrast.cbSize = sizeof(highContrast);
        if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(highContrast), &highContrast, 0)
            && (highContrast.dwFlags & HCF_HIGHCONTRASTON)) return;

        const wchar_t* face = english ? L"Segoe UI" : L"Microsoft YaHei UI";
        font_ = createFont(14.0f, FW_NORMAL, face);
        headerFont_ = createFont(12.0f, FW_NORMAL, face);
        smallFont_ = createFont(11.5f, FW_NORMAL, face);
        background_ = CreateSolidBrush(surface_);
    }

    CatPopupMenu(const CatPopupMenu&) = delete;
    CatPopupMenu& operator=(const CatPopupMenu&) = delete;

    ~CatPopupMenu() {
        if (active_ == this) active_ = nullptr;
        if (background_) DeleteObject(background_);
        if (smallFont_) DeleteObject(smallFont_);
        if (headerFont_) DeleteObject(headerFont_);
        if (font_) DeleteObject(font_);
    }

    template<typename IconForItem>
    void style(HMENU menu, const IconForItem& iconForItem) {
        if (!background_ || !font_ || !headerFont_ || !smallFont_) return;
        HDC dc = GetDC(nullptr);
        if (!dc) return;
        active_ = this;
        activeSubmenu_ = nullptr;
        styleItems(menu, iconForItem, dc, true);
        ReleaseDC(nullptr, dc);
    }

    struct Placement {
        POINT anchor{};
        UINT flags = 0;
        bool useExclude = false;
        RECT excludeRect{};
    };

    static Placement computePlacement(POINT cursor, const RECT& work, bool petVisible, const RECT& petRect,
                                      int rootW, int subW, int cascadeW, float dpiScale, bool rtlMenuDrop) {
        Placement out{};
        out.anchor = cursor;
        const int pad = static_cast<int>(std::lround(6.0f * std::max(0.85f, dpiScale)));
        const int trayBand = static_cast<int>(std::lround(24.0f * std::max(0.85f, dpiScale)));
        UINT alignH = rtlMenuDrop ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        UINT alignV = (cursor.y >= work.bottom - trayBand) ? TPM_BOTTOMALIGN : TPM_TOPALIGN;

        if (petVisible && PtInRect(&petRect, cursor)) {
            RECT inflated = petRect;
            InflateRect(&inflated, pad, pad);
            RECT occupied{};
            if (IntersectRect(&occupied, &inflated, &work)) {
                out.useExclude = true;
                out.excludeRect = occupied;
                const int leftRoom = static_cast<int>(occupied.left - work.left);
                const int rightRoom = static_cast<int>(work.right - occupied.right);
                const bool fitsLeft = cascadeW > 0 && leftRoom >= cascadeW;
                const bool fitsRight = cascadeW > 0 && rightRoom >= cascadeW;
                if (fitsLeft || fitsRight) {
                    const bool openLeft = fitsLeft && (!fitsRight || (cursor.x - occupied.left < occupied.right - cursor.x));
                    alignH = openLeft ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
                    out.anchor.x = openLeft ? occupied.left : occupied.right;
                } else if (leftRoom >= rootW || rightRoom >= rootW) {
                    const bool openLeft = leftRoom >= rightRoom;
                    alignH = openLeft ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
                    out.anchor.x = openLeft ? occupied.left : occupied.right;
                } else {
                    alignH = (work.right - cursor.x < cursor.x - work.left) ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
                    out.anchor.x = std::clamp(cursor.x, work.left, work.right);
                    alignV |= TPM_VERTICAL;
                }
                out.anchor.y = std::clamp(cursor.y, work.top, work.bottom);
                out.flags = TPM_RETURNCMD | TPM_RIGHTBUTTON | alignH | alignV;
                return out;
            }
        }

        // Non-pet anchor (e.g. system tray icon or screen edge): always flip inward when near monitor borders.
        const int rightSpace = static_cast<int>(work.right - cursor.x);
        const int leftSpace = static_cast<int>(cursor.x - work.left);
        const int needed = std::max(rootW + subW, cascadeW);
        if (needed > 0 && rightSpace < needed && leftSpace >= rootW) {
            alignH = TPM_RIGHTALIGN;
        } else if (rootW > 0 && leftSpace < rootW) {
            alignH = TPM_LEFTALIGN;
        }
        out.anchor.x = std::clamp(cursor.x, work.left, work.right);
        out.anchor.y = std::clamp(cursor.y, work.top, work.bottom);
        out.flags = TPM_RETURNCMD | TPM_RIGHTBUTTON | alignH | alignV;
        return out;
    }

    int rootWidth() const { return rootWidth_; }
    int submenuWidth() const { return submenuWidth_; }
    int cascadeWidth() const {
        return rootWidth_ > 0 ? rootWidth_ + submenuWidth_ + px(36) : 0;
    }

    static void onSubmenuPopup(HMENU submenu, bool opened) {
        if (!active_) return;
        if (opened) {
            if (submenu != active_->rootMenu_) active_->activeSubmenu_ = submenu;
        } else if (active_->activeSubmenu_ == submenu) {
            active_->activeSubmenu_ = nullptr;
        }
    }

    static bool measure(MEASUREITEMSTRUCT* item) {
        if (!active_ || !item || item->CtlType != ODT_MENU || !item->itemData) return false;
        const auto& row = *reinterpret_cast<const Row*>(item->itemData);
        item->itemWidth = row.width;
        if (row.separator) {
            item->itemHeight = active_->px(11);
        } else if (row.headerSlot == HeaderSlot::Top) {
            item->itemHeight = active_->px(27);
        } else if (row.headerSlot == HeaderSlot::Middle) {
            item->itemHeight = active_->px(22);
        } else if (row.headerSlot == HeaderSlot::Bottom) {
            item->itemHeight = active_->px(25);
        } else if (row.headerSlot == HeaderSlot::Single) {
            item->itemHeight = active_->px(28);
        } else {
            item->itemHeight = active_->px(34);
        }
        return true;
    }

    static bool draw(const DRAWITEMSTRUCT* item) {
        if (!active_ || !item || item->CtlType != ODT_MENU || !item->itemData) return false;
        active_->paint(*item, *reinterpret_cast<const Row*>(item->itemData));
        return true;
    }

private:
    enum class HeaderSlot { None, Top, Middle, Bottom, Single };

    struct Row {
        std::wstring label;
        Icon icon;
        UINT width;
        bool status;
        bool separator;
        bool destructive;
        HMENU subMenu;
        HeaderSlot headerSlot;
    };

    inline static CatPopupMenu* active_ = nullptr;
    std::deque<Row> rows_; // Stable item-data addresses throughout TrackPopupMenuEx.
    HMENU rootMenu_ = nullptr;
    HMENU activeSubmenu_ = nullptr;
    float scale_;
    int maxWidth_;
    int rootWidth_ = 0;
    int submenuWidth_ = 0;
    COLORREF surface_, infoCard_, infoBorder_, text_, headerText_, muted_;
    COLORREF hover_, pressed_, submenuOpen_, divider_, accent_, accentText_, danger_, dangerHover_;
    HFONT font_ = nullptr;
    HFONT headerFont_ = nullptr;
    HFONT smallFont_ = nullptr;
    HBRUSH background_ = nullptr;

    int px(float dip) const { return static_cast<int>(std::lround(dip * scale_)); }
    HFONT createFont(float size, int weight, const wchar_t* face) const {
        return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_SWISS, face);
    }

    template<typename IconForItem>
    void styleItems(HMENU menu, const IconForItem& iconForItem, HDC dc, bool rootMenu) {
        if (rootMenu) rootMenu_ = menu;
        MENUINFO surface{};
        surface.cbSize = sizeof(surface);
        surface.fMask = MIM_BACKGROUND;
        surface.hbrBack = background_;
        SetMenuInfo(menu, &surface);

        const int count = GetMenuItemCount(menu);
        // Count contiguous disabled info items at the top of the root menu so we can
        // stitch them cleanly into a single warm-tinted info card.
        int headerCount = 0;
        if (rootMenu) {
            for (int pos = 0; pos < count; ++pos) {
                MENUITEMINFOW probe{};
                probe.cbSize = sizeof(probe);
                probe.fMask = MIIM_FTYPE | MIIM_STATE;
                if (!GetMenuItemInfoW(menu, pos, TRUE, &probe)) break;
                if ((probe.fType & MFT_SEPARATOR) != 0 || (probe.fState & MFS_DISABLED) == 0) break;
                ++headerCount;
            }
        }

        for (int position = 0; position < count; ++position) {
            MENUITEMINFOW item{};
            item.cbSize = sizeof(item);
            item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STATE | MIIM_SUBMENU | MIIM_STRING;
            if (!GetMenuItemInfoW(menu, position, TRUE, &item)) continue;

            if (item.hSubMenu) styleItems(item.hSubMenu, iconForItem, dc, false);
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

            const Icon icon = iconForItem(menu, item);
            HeaderSlot slot = HeaderSlot::None;
            if (rootMenu && status && !separator && position < headerCount) {
                if (headerCount == 1) slot = HeaderSlot::Single;
                else if (position == 0) slot = HeaderSlot::Top;
                else if (position == headerCount - 1) slot = HeaderSlot::Bottom;
                else slot = HeaderSlot::Middle;
            }

            SIZE extent{};
            if (!separator) {
                HFONT measureFont = font_;
                if (slot == HeaderSlot::Top || slot == HeaderSlot::Middle || slot == HeaderSlot::Single) {
                    measureFont = headerFont_;
                } else if (status) {
                    measureFont = smallFont_;
                }
                const HGDIOBJ old = SelectObject(dc, measureFont);
                GetTextExtentPoint32W(dc, label.data(), static_cast<int>(label.size()), &extent);
                SelectObject(dc, old);
            }

            const int minimumWidth = px(rootMenu ? (status ? 248 : 216) : 132);
            const int extraPad = item.hSubMenu ? px(74) : px(64);
            const int width = separator ? 0 : std::min(maxWidth_,
                std::max(minimumWidth, static_cast<int>(extent.cx) + extraPad));
            int& widest = rootMenu ? rootWidth_ : submenuWidth_;
            widest = std::max(widest, width);
            const bool destructive = (icon == Icon::Quit);
            rows_.push_back({std::move(label), icon, static_cast<UINT>(width),
                             status, separator, destructive, item.hSubMenu, slot});
            item.fMask = MIIM_FTYPE | MIIM_DATA;
            item.fType |= MFT_OWNERDRAW;
            item.dwItemData = reinterpret_cast<ULONG_PTR>(&rows_.back());
            if (!SetMenuItemInfoW(menu, position, TRUE, &item)) rows_.pop_back();
        }
    }

    static Gdiplus::Color color(COLORREF value, BYTE alpha = 255) {
        return Gdiplus::Color(alpha, GetRValue(value), GetGValue(value), GetBValue(value));
    }

    static void addRoundedRect(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float radius) {
        const float d = std::min(radius * 2.0f, std::min(w, h));
        if (d <= 0.1f) {
            path.AddRectangle(Gdiplus::RectF(x, y, w, h));
            return;
        }
        path.AddArc(x, y, d, d, 180, 90);
        path.AddArc(x + w - d, y, d, d, 270, 90);
        path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        path.AddArc(x, y + h - d, d, d, 90, 90);
        path.CloseFigure();
    }

    void paintHeaderCard(Gdiplus::Graphics& g, const RECT& bounds, HeaderSlot slot) const {
        const float insetX = static_cast<float>(px(6));
        const float x = static_cast<float>(bounds.left) + insetX;
        const float w = std::max(1.0f, static_cast<float>(bounds.right - bounds.left) - 2.0f * insetX);
        const float top = static_cast<float>(bounds.top);
        const float bot = static_cast<float>(bounds.bottom);
        const float padTop = (slot == HeaderSlot::Top || slot == HeaderSlot::Single) ? static_cast<float>(px(4)) : 0.0f;
        const float padBot = (slot == HeaderSlot::Bottom || slot == HeaderSlot::Single) ? static_cast<float>(px(4)) : 0.0f;
        const float r = static_cast<float>(px(8));

        Gdiplus::SolidBrush fillBrush(color(infoCard_));
        Gdiplus::Pen borderPen(color(infoBorder_), 1.0f);

        if (slot == HeaderSlot::Single) {
            Gdiplus::GraphicsPath p;
            addRoundedRect(p, x + 0.5f, top + padTop + 0.5f, w - 1.0f, (bot - top - padTop - padBot) - 1.0f, r);
            g.FillPath(&fillBrush, &p);
            g.DrawPath(&borderPen, &p);
            return;
        }
        if (slot == HeaderSlot::Top) {
            const float y0 = top + padTop + 0.5f;
            const float h = (bot - y0) + r + 2.0f;
            Gdiplus::GraphicsPath p;
            addRoundedRect(p, x + 0.5f, y0, w - 1.0f, h, r);
            g.FillPath(&fillBrush, &p);
            g.DrawPath(&borderPen, &p);
            return;
        }
        if (slot == HeaderSlot::Middle) {
            g.FillRectangle(&fillBrush, x + 0.5f, top, w - 1.0f, bot - top);
            g.DrawLine(&borderPen, x + 0.5f, top, x + 0.5f, bot);
            g.DrawLine(&borderPen, x + w - 0.5f, top, x + w - 0.5f, bot);
            return;
        }
        if (slot == HeaderSlot::Bottom) {
            const float y1 = bot - padBot - 0.5f;
            const float h = (y1 - top) + r + 2.0f;
            Gdiplus::GraphicsPath p;
            addRoundedRect(p, x + 0.5f, top - r - 2.0f, w - 1.0f, h, r);
            g.FillPath(&fillBrush, &p);
            g.DrawPath(&borderPen, &p);
        }
    }

    void paint(const DRAWITEMSTRUCT& item, const Row& row) const {
        const RECT bounds = item.rcItem;
        const int saved = SaveDC(item.hDC);
        if (!saved) return;
        IntersectClipRect(item.hDC, bounds.left, bounds.top, bounds.right, bounds.bottom);
        FillRect(item.hDC, &bounds, background_);

        const bool isSelected = (item.itemState & ODS_SELECTED) != 0 && !row.status;
        const bool mousePressed = (GetKeyState(VK_LBUTTON) < 0) || (GetKeyState(VK_RBUTTON) < 0);
        // Require ODS_SELECTED so moving focus from one submenu row to a sibling item
        // immediately clears the previous row's blue highlight even before WM_UNINITMENUPOPUP fires.
        const bool isSubmenuExpanded = isSelected && row.subMenu != nullptr && activeSubmenu_ == row.subMenu;
        const bool isPressed = isSelected && mousePressed && !isSubmenuExpanded;
        const bool isChecked = (item.itemState & ODS_CHECKED) != 0;

        float iconCenterY = (bounds.top + bounds.bottom) * 0.5f;
        if (row.headerSlot == HeaderSlot::Top) iconCenterY += px(2);
        else if (row.headerSlot == HeaderSlot::Bottom) iconCenterY -= px(2);

        {
            Gdiplus::Graphics graphics(item.hDC);
            graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

            if (row.separator) {
                Gdiplus::Pen line(color(divider_), 1.0f);
                const float midY = std::floor((bounds.top + bounds.bottom) * 0.5f) + 0.5f;
                graphics.DrawLine(&line, static_cast<float>(bounds.left + px(12)), midY,
                                  static_cast<float>(bounds.right - px(12)), midY);
            } else {
                if (row.headerSlot != HeaderSlot::None) {
                    paintHeaderCard(graphics, bounds, row.headerSlot);
                } else if (isSelected || isSubmenuExpanded) {
                    const float insetX = static_cast<float>(px(6));
                    const float insetY = static_cast<float>(px(2));
                    const float pillX = static_cast<float>(bounds.left) + insetX;
                    const float pillY = static_cast<float>(bounds.top) + insetY;
                    const float pillW = std::max(1.0f, static_cast<float>(bounds.right - bounds.left) - 2.0f * insetX);
                    const float pillH = std::max(1.0f, static_cast<float>(bounds.bottom - bounds.top) - 2.0f * insetY);
                    Gdiplus::GraphicsPath highlight;
                    addRoundedRect(highlight, pillX, pillY, pillW, pillH, static_cast<float>(px(7)));

                    COLORREF fillCol = row.destructive
                        ? dangerHover_
                        : (isPressed ? pressed_ : isSubmenuExpanded ? submenuOpen_ : hover_);
                    Gdiplus::SolidBrush brush(color(fillCol));
                    graphics.FillPath(&brush, &highlight);

                    if (isPressed && !row.destructive) {
                        Gdiplus::Pen pressRing(color(accent_, 115), 1.0f);
                        graphics.DrawPath(&pressRing, &highlight);
                    } else if (isSubmenuExpanded) {
                        // Crisp CXMT Blue left indicator pill when a submenu is expanded.
                        Gdiplus::GraphicsPath pip;
                        const float pipH = std::max(8.0f, pillH - px(12));
                        addRoundedRect(pip, pillX + px(2.5f), pillY + (pillH - pipH) * 0.5f,
                                       static_cast<float>(px(3)), pipH, static_cast<float>(px(1.5f)));
                        Gdiplus::SolidBrush pipBrush(color(accent_));
                        graphics.FillPath(&pipBrush, &pip);
                    }
                }

                COLORREF iconColor = muted_;
                if (row.headerSlot == HeaderSlot::Top || row.headerSlot == HeaderSlot::Middle || row.headerSlot == HeaderSlot::Single) {
                    iconColor = muted_;
                } else if (row.destructive && (isSelected || isPressed)) {
                    iconColor = danger_;
                } else if (isChecked || isSelected || isSubmenuExpanded) {
                    iconColor = accent_;
                }
                const float iconX = static_cast<float>(bounds.left + px(row.headerSlot != HeaderSlot::None ? 23 : 22));
                drawIcon(graphics, row.icon, isChecked, iconColor, iconX, iconCenterY);
            }
        }

        if (!row.separator) {
            HFONT useFont = font_;
            COLORREF txtColor = text_;
            if (row.headerSlot == HeaderSlot::Top || row.headerSlot == HeaderSlot::Middle || row.headerSlot == HeaderSlot::Single) {
                useFont = headerFont_;
                txtColor = headerText_;
            } else if (row.status) {
                useFont = smallFont_;
                txtColor = muted_;
            } else if (row.destructive && (isSelected || isPressed)) {
                txtColor = danger_;
            } else if (isPressed || isSubmenuExpanded) {
                txtColor = accentText_;
            }

            SelectObject(item.hDC, useFont);
            SetBkMode(item.hDC, TRANSPARENT);
            SetTextColor(item.hDC, txtColor);
            RECT textBounds = bounds;
            if (row.headerSlot == HeaderSlot::Top) textBounds.top += px(4);
            else if (row.headerSlot == HeaderSlot::Bottom) textBounds.bottom -= px(4);
            textBounds.left += px(row.headerSlot != HeaderSlot::None ? 40 : 38);
            textBounds.right -= px(row.subMenu ? 26 : 16);
            DrawTextW(item.hDC, row.label.c_str(), static_cast<int>(row.label.size()), &textBounds,
                      DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
        RestoreDC(item.hDC, saved);
    }

    void drawIcon(Gdiplus::Graphics& graphics, Icon icon, bool checked, COLORREF strokeCol, float x, float y) const {
        if (icon == Icon::None && !checked) return;
        const auto state = graphics.Save();
        graphics.TranslateTransform(x, y);
        const float iconScale = scale_ * 0.88f;
        graphics.ScaleTransform(iconScale, iconScale);
        Gdiplus::Pen stroke(color(strokeCol), checked ? 1.85f : 1.45f);
        stroke.SetStartCap(Gdiplus::LineCapRound);
        stroke.SetEndCap(Gdiplus::LineCapRound);
        stroke.SetLineJoin(Gdiplus::LineJoinRound);
        switch (icon) {
            case Icon::Bonus: {
                Gdiplus::GraphicsPath ingot;
                ingot.AddBezier(-8.5f, -2.3f, -6.6f, -2.0f, -5.7f, 0.0f, -3.7f, 0.0f);
                ingot.AddBezier(-3.7f, 0.0f, -3.4f, -5.4f, 3.4f, -5.4f, 3.7f, 0.0f);
                ingot.AddBezier(3.7f, 0.0f, 5.7f, 0.0f, 6.6f, -2.0f, 8.5f, -2.3f);
                ingot.AddBezier(8.5f, -2.3f, 8.0f, 3.7f, 4.2f, 5.0f, 0.0f, 5.0f);
                ingot.AddBezier(0.0f, 5.0f, -4.2f, 5.0f, -8.0f, 3.7f, -8.5f, -2.3f);
                ingot.CloseFigure();
                graphics.DrawPath(&stroke, &ingot);
                break;
            }
            case Icon::Payday: {
                Gdiplus::GraphicsPath note;
                addRoundedRect(note, -8.5f, -5.5f, 17.0f, 11.0f, 1.8f);
                graphics.DrawPath(&stroke, &note);
                const Gdiplus::PointF yuan[]{ {-2.2f, -2.9f}, {0.0f, -0.3f}, {2.2f, -2.9f} };
                graphics.DrawLines(&stroke, yuan, ARRAYSIZE(yuan));
                graphics.DrawLine(&stroke, 0.0f, -0.3f, 0.0f, 3.0f);
                graphics.DrawLine(&stroke, -2.0f, 0.2f, 2.0f, 0.2f);
                graphics.DrawLine(&stroke, -1.7f, 1.9f, 1.7f, 1.9f);
                graphics.DrawLine(&stroke, -6.0f, -2.6f, -4.9f, -2.6f);
                graphics.DrawLine(&stroke, 4.9f, 2.6f, 6.0f, 2.6f);
                break;
            }
            case Icon::Stats:
                graphics.DrawLine(&stroke, -5.0f, 4.5f, -5.0f, 0.0f);
                graphics.DrawLine(&stroke, 0.0f, 4.5f, 0.0f, -4.5f);
                graphics.DrawLine(&stroke, 5.0f, 4.5f, 5.0f, -1.8f);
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
            case Icon::Settings: {
                constexpr float toothAngle = 3.14159265f / 4.0f;
                Gdiplus::PointF outline[32];
                for (int tooth = 0; tooth < 8; ++tooth) {
                    constexpr float offsets[]{ -0.32f, -0.17f, 0.17f, 0.32f };
                    constexpr float radii[]{ 5.4f, 7.3f, 7.3f, 5.4f };
                    for (int edge = 0; edge < 4; ++edge) {
                        const float angle = tooth * toothAngle + offsets[edge];
                        outline[tooth * 4 + edge] = {radii[edge] * std::cos(angle), radii[edge] * std::sin(angle)};
                    }
                }
                graphics.DrawPolygon(&stroke, outline, ARRAYSIZE(outline));
                graphics.DrawEllipse(&stroke, -2.15f, -2.15f, 4.3f, 4.3f);
                break;
            }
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
