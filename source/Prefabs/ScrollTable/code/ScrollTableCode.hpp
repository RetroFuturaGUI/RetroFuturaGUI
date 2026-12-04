#pragma once
#include "ScrollTableCode_p.hpp"
#include "TableScrollBars.hpp"
#include <memory>

namespace RetroFuturaGUI::Prefabs
{
    /// @brief The ScrollTable prefab. Keeps the table and its sliders in step, and shows a slider only while the table overflows on its axis
    class ScrollTableCode final : public ScrollTableCode_p
    {
    public:
        explicit ScrollTableCode(const ScrollTable& widgets) : ScrollTableCode_p(widgets) {}

        /// @brief Sets how thick the sliders are, in pixels. 14 by default. A slider takes half the prefab at most
        void SetScrollBarThickness(const f32 thickness);

        /// @brief Returns how thick the sliders are, in pixels
        f32 GetScrollBarThickness() const;

    privateSlots:
        void Initialize() override;
        void FollowTable() override;

    private:
        /// @brief Shows each slider while its axis overflows, its track as thick as set and the table taking the rest
        void layOut();

        std::unique_ptr<TableScrollBars> _scrollBars; //made once the widgets are there
        f32 _thickness { 14.0f };
        static constexpr f32 _collapsedShare { 0.0001f }; //a Lasagna track can't be 0 wide, so a hidden slider's is this thin
        glm::vec2 _shownShares { -1.0f }; //the sliders' tracks as last set: x the vertical one's column, y the horizontal one's row
    };
}