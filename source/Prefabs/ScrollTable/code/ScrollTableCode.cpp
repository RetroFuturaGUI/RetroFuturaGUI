#include "ScrollTableCode.hpp"
#include <algorithm>

void RetroFuturaGUI::Prefabs::ScrollTableCode::SetScrollBarThickness(const f32 thickness)
{
    _thickness = std::max(thickness, 0.0f);
    _shownShares = glm::vec2(-1.0f);
    layOut();
}

f32 RetroFuturaGUI::Prefabs::ScrollTableCode::GetScrollBarThickness() const
{
    return _thickness;
}

void RetroFuturaGUI::Prefabs::ScrollTableCode::Initialize()
{
    Table* content { _widgets._Content.Get() };

    if(!content)
        return;

    _scrollBars = std::make_unique<TableScrollBars>(*content, _widgets._VerticalScroll.Get(), _widgets._HorizontalScroll.Get());
    layOut();
}

void RetroFuturaGUI::Prefabs::ScrollTableCode::FollowTable()
{
    if(!_scrollBars)
        return;

    _scrollBars->Follow();
    layOut();
}

void RetroFuturaGUI::Prefabs::ScrollTableCode::layOut()
{
    Lasagna* root { _widgets._Root.Get() };

    if(!root)
        return;

    if(!_scrollBars)
        return;

    const glm::vec3 size { root->GetSize() };

    if(0.0f >= size.x || 0.0f >= size.y)
        return;

    const bool
        isOverflowingDown { _scrollBars->IsOverflowing(true) },
        isOverflowingAcross { _scrollBars->IsOverflowing(false) };
    const glm::vec2 shares
    {
        isOverflowingDown ? std::clamp(_thickness / size.x, _collapsedShare, 0.5f) : _collapsedShare,
        isOverflowingAcross ? std::clamp(_thickness / size.y, _collapsedShare, 0.5f) : _collapsedShare
    };

    if(shares == _shownShares)
        return;

    _shownShares = shares;
    root->SetColumnDefinition({ 1.0f - shares.x, shares.x });
    root->SetRowDefinition({ 1.0f - shares.y, shares.y });
    root->ShowWidget("VerticalScroll", isOverflowingDown);
    root->ShowWidget("HorizontalScroll", isOverflowingAcross);
}