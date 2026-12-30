#pragma once
#include "Background.hpp"
#include "Border.hpp"
#include "IClickable.hpp"
#include "ITableWidget.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "Projection.hpp"
#include "Frame.hpp"
#include "Plane.hpp"
#include "ResourceManager.hpp"
#include "SvgTexture.hpp"
#include "config.hpp"
#include "TableText.hpp"
#include "TextEditor.hpp"
#include "TableColor.hpp"
#include "TableCheckBox.hpp"
#include "TableStyles.hpp"
#include "Box.hpp"
#include "TableImage.hpp"
#include "TrackIndex.hpp"
#include <array>
#include <chrono>
#include <memory>
#include <limits>
#include <span>
#include <string>
#include "Definitions.hpp"

namespace RetroFuturaGUI
{
    class Table final : public IWidget, public IClickable
    {
    public:
        enum class TableOrientation : u32
        {
            Row,
            Column
        };

        enum class TrackSizing : u32
        {
            Star,  // takes a share of whatever viewport space the Fixed/Auto tracks left over
            Fixed, // absolute pixel size
            Auto   // sized to the track's content
        };

        enum class HeaderPosition : u32
        {
            None,
            Top,
            Bottom,
            Left,
            Right
        };

        enum class RowSelection : u32
        {
            None,
            Single,
            Multiple
        };

        /// @brief How an edit of a text cell ended.
        enum class EditEnd : u32
        {
            Kept, //keep changed
            Cancelled //discard changes (esc pressed)
        };

        /// @brief Where a drag of the selected rows is. The table keeps the press until the left mouse button is released
        enum class SelectionDragPhase : u32
        {
            Started, // drag past threshold
            Moved,
            Released, // left mouse button released - the rows are dropped here
            Cancelled // Escape, or the table took the rows away
        };

        enum class ResizableTracks : u32
        {
            None = 0,
            Columns = 1,
            Rows = 1 << 1
        };

        friend constexpr ResizableTracks operator |(const ResizableTracks left, const ResizableTracks right)
        {
            return static_cast<ResizableTracks>(static_cast<u32>(left) | static_cast<u32>(right));
        }

        /// @brief Whether the mask holds the given tracks
        static constexpr bool HasResizableTracks(const ResizableTracks tracks, const ResizableTracks part)
        {
            return 0 != (static_cast<u32>(tracks) & static_cast<u32>(part));
        }

        /// @brief Sizing policy for one row or column.
        struct TrackDefinition
        {
            TrackSizing _Sizing { TrackSizing::Star };
            f32 _Value { 1.0f }; // Star: a relative weight. Fixed/Auto: pixels.

            bool operator ==(const TrackDefinition&) const = default;
        };

    private:
        struct BodyCell;
        using RowFlags = std::vector<u8>; //a byte per row rather than std::vector<bool>'s bits, so finding the set ones is a byte search, fast in Debug too

    public:
        /// @brief A table's tracks and text cells built apart from it, on any thread, then handed over at once by SetContent, so a
        ///        big table fills without its frame paying for every cell. It touches nothing of a table's and no GL state
        class Content
        {
        public:
            Content() = default;
            Content(std::vector<TrackDefinition> rowDefinition, std::vector<TrackDefinition> columnDefinition);
            Content(const Content&) = delete;
            Content(Content&&) noexcept;
            ~Content();
            auto operator =(const Content&) = delete;
            Content& operator =(Content&&) noexcept;

            /// @brief Makes the cell a text cell holding text. Does nothing outside the tracks
            void SetText(std::string text, const uSize row, const uSize column);

            uSize GetRowCount() const;
            uSize GetColumnCount() const;

        private:
            friend class Table;
            std::vector<TrackDefinition>
                _rowDefinition {},
                _columnDefinition {};
            std::vector<BodyCell> _cells {}; //row after row, as many per row as there are columns
        };

        Table(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Table(const Table&) = delete;
        Table(Table&&) = delete;
        auto operator =(const Table&) = delete;
        auto operator =(Table&&) = delete;
        /// @brief Sets the gap/padding between a cell's edge and the checkbox drawn in it, in pixels. The box stays the largest centered square that fits.
        void SetCheckBoxPadding(const f32 padding);

        /// @brief Returns the gap/padding between a cell's edge and the checkbox drawn in it, in pixels
        f32 GetCheckBoxPadding() const;

        /// @brief Sets the gap/padding between a checkbox's border and its checkmark in pixels.
        void SetCheckBoxInnerPadding(const f32 padding);

        /// @brief Returns the gap/padding between a checkbox's border and its checkmark in pixels
        f32 GetCheckBoxInnerPadding() const;
        void SetTableOrientation(const TableOrientation orientation);

        /// @brief Returns whether a row or a column is what gets selected, picked and dropped on
        TableOrientation GetTableOrientation() const;
        void SetTrackAlternatingColorCount(const uSize variantCount);

        /// @brief Returns how many track looks alternate, at least 1
        uSize GetTrackAlternatingColorCount() const;

        struct TableCell
        {
            std::unique_ptr<ITableWidget> _TableWidget {};
            Vector3
                _PositionPixels { 0.0f },
                _PositionNormalized { 0.0f },
                _SizePixels { 0.0f },
                _SizeNormalized { 0.0f },
                _PaddingPixels { 0.0f },
                _PaddingNormalized { 0.0f };
            u32 
                _RowSpan { 1 },
                _ColSpan { 1 };
            bool _SpanOccupied = false;
            SizingMode _SizingMode { SizingMode::FILL };
            ITableWidget::TableWidgetTypeID _TableWidgetTypeID { ITableWidget::TableWidgetTypeID::None };
            Table* _ParentTable { nullptr };
        };

        void Draw() override;
                
        /// @brief Connects a slot to be called when the text content changes.
        /// @param async If true, the slot is invoked asynchronously.
        void Connect_OnTextChange(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnTextChange slot.
        void Disconnect_OnTextChange(const typename Signal<>::Slot& slot);

        /// @brief Sets the cell's contents in UTF-8. Does not give the cell a value store.
        void SetValue(std::string_view text, const TrackIndex& index, const bool emitSignal);

        /// @brief Sets the cell's contents in UTF-8. Without it, a text in quotes would become a CheckBox since C++ prefers turning a pointer into a bool
        void SetValue(const char* text, const TrackIndex& index, const bool emitSignal);

        /// @brief Sets the cell's contents bool (checkbox)
        void SetValue(const bool value, const TrackIndex& index, const bool emitSignal);

        /// @brief Sets the cell's value, rendered in the cell's numeric base and precision.
        template<NumericValueType T>
        void SetValue(const T value, const TrackIndex& index, const bool emitSignal)
        {
            BodyCell* cell { cellAt(index._Row, index._Column) };

            if(!cell)
                return;

            if(cell->_Type != ITableWidget::TableWidgetTypeID::TableText)
                return;

            if(!cell->_ValueStore)
                cell->_ValueStore = std::make_unique<TextTypes>();

            cell->_ValueStore->SetValue(value);
            cell->_Text = cell->_ValueStore->GetValueText();
            refreshShownText(index._Row, index._Column);

            if(!emitSignal)
                return;

            _onTextChangeAsync.EmitAsync();
            _onTextChange.Emit();
        }

        /// @brief Sets the TableWidget contents in color.
        void SetTableWidget(const Vector4 color, const TrackIndex& index, const bool emitSignal);

        /// @brief Returns the color of a color cell, transparent for a cell holding something else
        Vector4 GetColor(const TrackIndex& index) const;

        /// @brief Makes the cell an image cell showing the texture, fitted inside it; nullptr shows nothing. The table doesn't
        ///        own the texture, which has to outlive the cell's value: set another before destroying it.
        void SetValue(const ITexture* texture, const TrackIndex& index);

        /// @brief The empty space between an image cell's picture and the cell's edges.
        void SetImagePadding(const f32 padding);

        /// @brief Returns the empty space between an image cell's picture and the cell's edges
        f32 GetImagePadding() const;

        /// @brief The rows in view, from first up to end, which a caller filling image cells lazily fills first.
        void GetDisplayedRows(uSize& firstOut, uSize& endOut) const;

        /// @brief Sets the row/column tracks as Star weights, for callers that just want plain proportions.
        void SetTrackDefinitions(const std::vector<f32>& rowDefinition, const std::vector<f32>& columnDefinition);

        /// @brief Sets the row/column tracks with explicit sizing policies. Fixed/Auto tracks are what let the content outgrow the table and become scrollable.
        void SetTrackDefinitions(const std::vector<TrackDefinition>& rowDefinition, const std::vector<TrackDefinition>& columnDefinition);

        /// @brief Takes a Content's tracks and cells in place of its own, as SetTrackDefinitions followed by SetValue for each cell
        ///        would, without signals. The selection goes, as with SetTrackDefinitions
        /// @return The tracks and cells it held before, for the caller to free where it likes. A big table's take a while
        Content SetContent(Content&& content);

        /// @brief Sets one column's sizing policy, keeping the cells. Does nothing for a column the table doesn't have
        void SetColumnDefinition(const uSize column, const TrackDefinition& definition);

        /// @brief Sets one row's sizing policy, keeping the cells. Does nothing for a row the table doesn't have
        void SetRowDefinition(const uSize row, const TrackDefinition& definition);

        /// @brief Returns one column's sizing policy, the default one for a column the table doesn't have
        TrackDefinition GetColumnDefinition(const uSize column) const;

        /// @brief Returns one row's sizing policy, the default one for a row the table doesn't have
        TrackDefinition GetRowDefinition(const uSize row) const;

        /// @brief Returns the width a column is drawn at, in pixels; 0 for a column the table doesn't have
        f32 GetColumnWidth(const uSize column) const;

        /// @brief Returns the height a row is drawn at, in pixels; 0 for a row the table doesn't have
        f32 GetRowHeight(const uSize row) const;

        /// @brief Sets which tracks the user may resize: dragging the line after a column in the column header sets its width,
        ///        the line after a row in the row header its height. Both by default. A dragged track becomes Fixed at its new size,
        ///        and the Star tracks share what is left, so the content can grow past the table and scroll
        void SetResizableTracks(const ResizableTracks tracks);

        /// @brief Returns which tracks the user may resize
        ResizableTracks GetResizableTracks() const;

        /// @brief Sets how small the user may drag a track, in pixels (12 by default). Code may still set smaller ones
        void SetMinimumTrackSize(const f32 size);

        /// @brief Returns how small the user may drag a track
        f32 GetMinimumTrackSize() const;

        /// @brief Scrolls the content, in pixels from its top-left, clamped to the scrollable extent.
        void SetScrollPosition(const Vector2& scrollPosition);

        void SetHorizontalScrollPosition(const f32 scrollPosition);

        void SetVerticalScrollPosition(const f32 scrollPosition);

        Vector2 GetScrollPosition() const;

        f32 GetHorizontalScrollPosition() const;

        f32 GetVerticalScrollPosition() const;

        /// @brief Sets how far one line of the mouse wheel scrolls, in pixels (20 by default)
        void SetWheelScrollStep(const f32 step);

        /// @brief Returns how far one line of the mouse wheel scrolls, in pixels
        f32 GetWheelScrollStep() const;

        /// @brief Returns the value of the cell at the given index, converted to T.
        template<NumericValueType T>
        T GetValue(const TrackIndex& index) const
        {
            const BodyCell* cell { cellAt(index._Row, index._Column) };

            if(!cell)
                return T {};

            if(cell->_Type != ITableWidget::TableWidgetTypeID::TableText)
                return T {};

            if(!cell->_ValueStore)
                return T {};

            return cell->_ValueStore->GetValue<T>();
        }

        bool GetValue(const TrackIndex& index) const;

        /// @brief Returns the total size of all tracks laid end to end, which may exceed the table's own size.
        Vector2 GetContentExtent() const;

        /// @brief Returns how far the content can scroll on each track before its far edge meets the viewport's; zero when it fits.
        Vector2 GetMaxScroll() const;

        /// @brief Returns the text content, in UTF-8.
        const std::string& GetText(const TrackIndex& index) const;

        void SetRowWidgetTypes(const std::vector<ITableWidget::TableWidgetTypeID>& rowWidgetTypes);

        /// @brief Returns the widget type each row was set to hold
        const std::vector<ITableWidget::TableWidgetTypeID>& GetRowWidgetTypes() const;

        void ShowHorizontalHeader(const bool show);

        /// @brief Returns whether the column header band shows
        bool IsHorizontalHeaderShown() const;

        void ShowVerticalHeader(const bool show);

        /// @brief Returns whether the row header band shows
        bool IsVerticalHeaderShown() const;

        void SetHorizontalHeaderPosition(const HeaderPosition position);

        /// @brief Returns whether the column header band sits at the top or the bottom
        HeaderPosition GetHorizontalHeaderPosition() const;

        void SetVerticalHeaderPosition(const HeaderPosition position);

        /// @brief Returns whether the row header band sits at the left or the right
        HeaderPosition GetVerticalHeaderPosition() const;

        void SetHorizontalHeaderTexts(const std::vector<std::string>& texts);

        void SetHorizontalHeaderText(std::string_view text, const uSize columnIndex);

        /// @brief Returns the column header's text, empty past the last column or until set
        std::string_view GetHorizontalHeaderText(const uSize columnIndex) const;

        void SetVerticalHeaderTexts(const std::vector<std::string>& texts);

        void SetVerticalHeaderText(std::string_view text, const uSize rowIndex);

        /// @brief Returns the row header's text, empty past the last row or until set
        std::string_view GetVerticalHeaderText(const uSize rowIndex) const;

        /// @brief Sets the height of the column header band, in pixels. Taken out of the content viewport.
        void SetHorizontalHeaderSize(const f32 size);

        /// @brief Returns the height of the column header band, in pixels
        f32 GetHorizontalHeaderSize() const;

        /// @brief Sets the width of the row header band, in pixels. Taken out of the content viewport.
        void SetVerticalHeaderSize(const f32 size);

        /// @brief Returns the width of the row header band, in pixels
        f32 GetVerticalHeaderSize() const;

    //Text interaction
        void SetTrackReadOnly(const uSize trackIndex, const bool readOnly);

        bool IsTrackReadOnly(const uSize trackIndex) const;

        /// @brief Sets the caret's size, in pixels. Width is fixed at 2 pixels
        void SetCaretSize(const Vector2& size);

        /// @brief Returns the cell currently being edited, or false when no cell has focus.
        bool GetEditedCell(uSize& outRow, uSize& outColumn) const;

        /// @brief Returns the caret for styling: GetCaret().SetColors(...)
        Caret& GetCaret();
        const Caret& GetCaret() const;

        /// @brief Returns the highlight behind the selection for styling: GetSelectedArea().SetColors(...)
        SelectedArea& GetSelectedArea();
        const SelectedArea& GetSelectedArea() const;

        /// @brief Returns the text most recently copied or cut
        const std::string& GetCopiedText() const;

        /// @brief Returns a pointer to the first selected character of the edited cell's UTF-8 string, or nullptr when nothing is selected. It
        ///        runs on to the string's end, not to the selection's. GetSelectedString has the selection alone. It stays valid until the text changes
        const char* GetSelection() const;

        /// @brief Returns the edited cell's selected text (UTF-8). Empty when nothing is selected
        std::string GetSelectedString() const;

        /// @brief Copies the edited cell's selection to the clipboard
        void CopySelectedText();

        /// @brief Cuts the edited cell's selection to the clipboard unless its track is read-only
        void CutSelectedText();

        /// @brief Replaces the selection, or inserts at the caret, with clipboard text unless the edited cell's track is read-only
        void PasteSelectedText();

        /// @brief Connects a slot to be called when the Enter key is pressed in an edited cell
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnEnterPressed(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Connects a slot to be called when the Enter key is released in an edited cell
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnEnterReleased(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Connects a slot to be called when text is copied
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnCopy(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Connects a slot to be called when text is pasted
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnPaste(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnEnterPressed slot
        void Disconnect_OnEnterPressed(const typename Signal<>::Slot& slot);

        /// @brief Disconnects a previously connected OnEnterReleased slot
        void Disconnect_OnEnterReleased(const typename Signal<>::Slot& slot);

        /// @brief Disconnects a previously connected OnCopy slot
        void Disconnect_OnCopy(const typename Signal<>::Slot& slot);

        /// @brief Disconnects a previously connected OnPaste slot
        void Disconnect_OnPaste(const typename Signal<>::Slot& slot);

        /// @brief Gives up editing focus, hiding the caret and dropping any selection. The edit is kept!
        void EndEdit();

        /// @brief Starts editing a text cell from code (on a read-only track as well) and scrolls it into view
        void EditCell(const TrackIndex& index, const uSize selectedLength = std::numeric_limits<uSize>::max());

        /// @brief Connects a slot to an edit of a text cell ending (key press started or when EditCell() was called). The slot gets the cell, how the edit ended, and the cell's text then.
        void Connect_OnCellEditEnded(const typename Signal<TrackIndex, EditEnd, std::string>::Slot& slot, const bool async);

        void Disconnect_OnCellEditEnded(const typename Signal<TrackIndex, EditEnd, std::string>::Slot& slot);

    //Row selection
        /// @brief Sets whether a press on a text cell selects its row. In Column orientation it selects the column, since rows
        ///        there are the tracks the colors alternate along. A press on a read-only track then only selects, without a caret.
        ///        Drops the current selection without a signal.
        void SetRowSelection(const RowSelection selection);

        RowSelection GetRowSelection() const;

        /// @brief Returns the selected rows in ascending order. SetTrackDefinitions and SetTableOrientation drop them without a signal.
        std::vector<uSize> GetSelectedRows() const;

        /// @brief Selects the given rows instead of the current ones, skipping rows past the end. Single selection keeps the first. Does nothing while selection is off.
        void SelectRows(std::span<const uSize> rows, const bool emitSignal);

        void ClearSelection(const bool emitSignal);

        /// @brief Marks the row, or the column in Column orientation, that a drag would drop on: its background is drawn in the
        ///        drop target colors, over its own and the selection's. One row at a time; redefining the tracks takes it away.
        void SetDropTargetRow(const uSize row);

        /// @brief Returns whether a row is marked as the drop target
        bool HasDropTargetRow() const;

        /// @brief Returns the row, or the column in Column orientation, a drag would drop on. Meaningful while HasDropTargetRow
        uSize GetDropTargetRow() const;

        void ClearDropTargetRow();

        void Connect_OnSelectionChanged(const typename Signal<>::Slot& slot, const bool async);

        void Disconnect_OnSelectionChanged(const typename Signal<>::Slot& slot);

        /// @brief Connects a slot to a second press on the same row within the system's double-click time. The slot gets the row.
        void Connect_OnRowDoubleClicked(const typename Signal<uSize>::Slot& slot, const bool async);

        void Disconnect_OnRowDoubleClicked(const typename Signal<uSize>::Slot& slot);

        /// @brief Connects a slot to a slow double-click: a second press on the same row, the only one selected, that comes too
        ///        late for a double-click but within the slow double-click time, and is let go without a drag. The gesture a file
        ///        list renames with. The slot gets the row.
        void Connect_OnRowSlowDoubleClicked(const typename Signal<uSize>::Slot& slot, const bool async);

        void Disconnect_OnRowSlowDoubleClicked(const typename Signal<uSize>::Slot& slot);

        /// @brief Sets how long after the first press the second one makes a slow double-click: 500 to 1000 ms by default. It
        ///        never starts before the system's double-click time is over, so one pair of presses is never both.
        void SetSlowDoubleClickTime(const std::chrono::milliseconds earliest, const std::chrono::milliseconds latest);

        /// @brief Returns how long after the first press the second one makes a slow double-click at the earliest
        std::chrono::milliseconds GetSlowDoubleClickEarliestTime() const;

        /// @brief Returns how long after the first press the second one still makes a slow double-click
        std::chrono::milliseconds GetSlowDoubleClickLatestTime() const;

        /// @brief Connects a slot to the drag of the selected rows: a press on a selected row, or on any row in Single selection,
        ///        that moves past the drag threshold. The slot gets the phase and the pointer in window coordinates.
        void Connect_OnSelectionDrag(const typename Signal<SelectionDragPhase, Vector2>::Slot& slot, const bool async);

        void Disconnect_OnSelectionDrag(const typename Signal<SelectionDragPhase, Vector2>::Slot& slot);

        /// @brief Finds the row, or the column in Column orientation, under a window space point among those in view.
        bool GetRowAt(const Vector2& point, uSize& outRow) const;

    //Keyboard
        /// @brief Makes the arrow keys, Home, End, PageUp and PageDown move the selection, and Ctrl+A select every row, as a
        ///        selecting press does. Shift extends the selection; with Ctrl or Alt held the keys are left to the app.
        void TakeKeyboardFocus();

        /// @brief Returns whether the keys move the selection: the table took them last, and they still arrive at its window.
        bool HasKeyboardFocus() const;

    //Headers and scrolling
        /// @brief Connects a slot to a press on a column header. The slot gets the column.
        void Connect_OnHorizontalHeaderClicked(const typename Signal<uSize>::Slot& slot, const bool async);

        void Disconnect_OnHorizontalHeaderClicked(const typename Signal<uSize>::Slot& slot);

        /// @brief Connects a slot called when the user lets go of a column they resized, with the column and its new width in
        ///        pixels, so an app can keep the widths. Code setting a definition doesn't call it
        void Connect_OnColumnResized(const typename Signal<uSize, f32>::Slot& slot, const bool async);
        void Disconnect_OnColumnResized(const typename Signal<uSize, f32>::Slot& slot);

        /// @brief Connects a slot called when the user lets go of a row they resized, with the row and its new height in pixels
        void Connect_OnRowResized(const typename Signal<uSize, f32>::Slot& slot, const bool async);
        void Disconnect_OnRowResized(const typename Signal<uSize, f32>::Slot& slot);

        /// @brief Connects a slot to the table scrolling itself: to keep the row the keys moved to in view, or while a band or a
        ///        drag reaches past the rows. SetScrollPosition doesn't fire it.
        void Connect_OnScrolled(const typename Signal<>::Slot& slot, const bool async);

        void Disconnect_OnScrolled(const typename Signal<>::Slot& slot);

        /// @brief Scrolls just far enough for the row, or the column in Column orientation, to be in view.
        /// @param emitSignal Whether OnScrolled fires when it scrolled.
        void ScrollRowIntoView(const uSize row, const bool emitSignal);

        /// @brief Returns the look of the variant the nth track takes: the tracks take the variants in turn, so n wraps around the
        ///        variant count (SetTrackAlternatingColorCount). Only its Enabled colors alternate (see GetCellStyle)
        TrackStyle& GetTrackStyle(const uSize nthIndex);

        /// @brief Returns the look of the variant the nth track takes (see the other overload)
        const TrackStyle& GetTrackStyle(const uSize nthIndex) const;

        /// @brief Returns the look every track shares in the states besides Enabled, the drop target's colors and the inner border width
        CellStyle& GetCellStyle();

        /// @brief Returns the look every track shares in the states besides Enabled; see the other overload
        const CellStyle& GetCellStyle() const;

        /// @brief Returns the header cells' look
        HeaderStyle& GetHeaderStyle();

        /// @brief Returns the header cells' look
        const HeaderStyle& GetHeaderStyle() const;

        /// @brief Returns the checkbox every checkbox cell draws: its background, border and checkmark
        CellCheckBox& GetCellCheckBox();

        /// @brief Returns the checkbox every checkbox cell draws: its background, border and checkmark
        const CellCheckBox& GetCellCheckBox() const;

        /// @brief Returns the band a drag from off the selection draws. Translucent, so the rows show through
        Box& GetSelectionBand();

        /// @brief Returns the band a drag from off the selection draws
        const Box& GetSelectionBand() const;

        /// @brief Returns the table's background
        Background& GetBackground();

        /// @brief Returns the table's background
        const Background& GetBackground() const;

        /// @brief Returns the table's border
        Border& GetBorder();

        /// @brief Returns the table's border
        const Border& GetBorder() const;

    protected:
        void applySize(const Vector3& size) override;

        void applyPosition(const Vector3& position) override;

        /// @brief Ends a cell's edit once disabled, keeping what was typed, as EndEdit does
        void enabledChanged() override;

    private:
        struct MouseState
        {
            Vector2 _Position { 0.0f };
            bool
                _HasPosition { false },
                _IsInside { false },
                _IsPressed { false },
                _PressedThisFrame { false };
        };

        /// @brief One cell's value. Cells hold no widgets: a text cell in view borrows a TableText from a pool, and checkbox and
        ///        color cells draw through one shared widget each, so a table costs the same however many rows it has.
        struct BodyCell
        {
            std::string _Text {};                      //TableText, in UTF-8
            std::unique_ptr<TextTypes> _ValueStore {}; //a TableText set from a number or edited: what GetValue<T> reads
            Vector4 _Color { 0.0f };          //TableColor
            const ITexture* _Texture { nullptr }; //non-ownned TableImage
            ITableWidget::TableWidgetTypeID _Type { ITableWidget::TableWidgetTypeID::None };
            bool
                _IsChecked { false },    //TableCheckBox
                _HasShownText { false }; //a pooled TableText draws it, so a new value has to reach that one too
        };

        /// @brief A pooled TableText drawing a text cell in view, or the edited cell.
        struct ShownText
        {
            uSize
                _Row { 0 },
                _Column { 0 };
            std::unique_ptr<TableText> _Widget { nullptr };
        };

        /// @brief Resolves the tracks' sizes and offsets for the table's size, then lays out the view.
        void layoutCells();

        /// @brief Lays out what scrolling changes: the tracks in view, the pooled texts and the headers.
        void layoutView();
        void layoutHeaders();

        BodyCell* cellAt(const uSize row, const uSize column);
        const BodyCell* cellAt(const uSize row, const uSize column) const;

        /// @brief Returns the cell, of the given type: one that held another type drops what it held, and its TableText.
        BodyCell* cellOfType(const TrackIndex& index, const ITableWidget::TableWidgetTypeID type);

        /// @brief The cell's rect in window space.
        void cellRect(const uSize row, const uSize column, Vector3& outPosition, Vector3& outSize) const;

        /// @brief Returns the TableText drawing a text cell, taking one from the pool when the cell has none yet.
        TableText* bindText(const uSize row, const uSize column);

        /// @brief Returns the TableText drawing a cell, or nullptr when none does.
        TableText* shownTextAt(const uSize row, const uSize column) const;

        /// @brief Gives a cell's TableText back to the pool.
        void releaseText(const uSize row, const uSize column);

        /// @brief Gives every TableText back to the pool, the edited cell's too.
        void releaseTexts();

        /// @brief Writes a cell's text to the TableText drawing it, if one does.
        void refreshShownText(const uSize row, const uSize column);

        /// @brief Styles a TableText from the table's text defaults and colors, as it joins the pool.
        void styleText(TableText& text);

        /// @brief Styles every pooled TableText again after the defaults or colors changed, laying out the ones in view anew.
        void restyleTexts();

        /// @brief Gives every header text the header style's font, alignment and padding.
        void restyleHeaderTexts();

        /// @brief Takes what the edit made of the TableText into its cell, which parses it as its value.
        void syncEditedCell();

        /// @brief Finds the track holding an offset, from the tracks' start offsets followed by the content's end.
        static bool trackAtOffset(const std::vector<f32>& offsets, const f32 offset, uSize& outTrack);
        void resizeHeaders();
        void interact() override;
        void interactTableText(const MouseState& mouse);
        void interactTableCheckBox(const MouseState& mouse);

        /// @brief Flips a checkbox cell and emits OnClick and OnCheckBoxChange
        void toggleCheckBox(const uSize row, const uSize column);

        /// @brief Up and Down, or Left and Right for a table of columns, move the cursor row until the first or last hands the
        ///        direction on. Every direction is kept while a cell is edited
        bool takeSelectionDirection(const SelectionDirection direction) override;

        /// @brief Cancels the edit of a cell, when one is edited
        bool takeSelectionBack() override;

        /// @brief The confirm button. Edits or flips the first cell of the cursor row that takes it, the first row's without
        ///        one. While a cell is edited, it keeps the edit, as a controller has no Enter
        void confirmSelection();

        /// @brief Gives the keys back to the selection when its confirm button opened the edit, now that it ended
        void releaseSelectionFocus();

        /// @brief Returns whether a press on the text cell would place a caret in it, rather than only select its row.
        bool pressEditsTextCell(const uSize row, const uSize column) const;

        /// @brief Returns whether the mouse is over a text cell a press would edit, where it shows the text bar.
        bool isOverEditableText(const MouseState& mouse) const;

        /// @brief Returns whether the cell overlaps the scrolled viewport.
        bool isCellDisplayed(const uSize row, const uSize column) const;

        /// @brief Returns whether the cell is the one being edited.
        bool isEditCell(const uSize row, const uSize column) const;

        /// @brief Finds the visible cell of the given kind under a world-space point.
        bool findCellAt(const Vector2& point, const ITableWidget::TableWidgetTypeID typeID, uSize& outRow, uSize& outColumn) const;

        /// @brief Finds the selectable track under the pointer, which draws in the Hover colors, or in the Clicked ones while pressed
        void followHoveredTrack(const MouseState& mouse);

        /// @brief Shows the background and the border in the Hover colors while the pointer is over the table or the keys selected it
        void showFrameState(const bool isHovering);

        /// @brief The state a selectable track draws in: Disabled while the table is, Clicked or Hover under the pointer, then
        ///        Selected, else Enabled
        ColorState trackColorState(const uSize selectableTrack) const;

        /// @brief Draws the frame around a header band's visible part, in the header style's outer border width and colors
        /// @param cellCount The band's laid out cells, from the first.
        void drawHeaderOuterBorder(const std::vector<TableCell>& cells, const uSize cellCount, const bool isHorizontal);

        /// @brief Returns whether a window space point lies on the box of a checkbox cell, which can be smaller than the cell.
        bool isPointOnCheckBox(const Vector2& point, const uSize row, const uSize column);

        /// @brief Resolves which color state a checkbox cell draws in, from the hover/press state interact() recorded.
        ColorState checkBoxColorState(const uSize row, const uSize column) const;

        /// @brief Creates the cell's TableText if it has none yet, styled from the header defaults.
        void ensureHeaderWidget(TableCell& cell);

        /// @brief Returns the top-left world corner of the content viewport, i.e. the table's corner pushed in by any header bands.
        Vector2 getContentTopLeft() const;

        /// @brief Returns the space each header band takes out of the table: x for the row header's width, y for the column header's height.
        Vector2 getHeaderExtents() const;

        /// @brief Draws a text cell through its pooled TableText, in the row's text colors
        void drawTextCell(const uSize row, const uSize column, const TrackStyle& track, const ColorState state);

        /// @brief Draws a checkbox cell through the shared checkbox, fitted to the cell.
        void drawCheckBoxCell(const BodyCell& cell, const uSize row, const uSize column, const Vector3& position, const Vector3& size, const TrackStyle& track, const ColorState trackState);

        /// @brief Draws a color cell through the shared color swatch.
        void drawColorCell(const BodyCell& cell, const Vector3& position, const Vector3& size);
        void drawImageCell(const BodyCell& cell, const Vector3& position, const Vector3& size);

        /// @brief Draws one header band's cells, with the band's own backgrounds and borders.
        void drawHeaderBand(std::vector<TableCell>& cells, const uSize first, const uSize end);

        /// @brief Resolves each track to a pixel size: Fixed/Auto take their own value, Star tracks divide what the viewport has left.
        static void resolveTrackSizes(const std::vector<TrackDefinition>& tracks, const f32 viewportExtent, std::vector<f32>& outSizes);

        /// @brief Finds the half-open [first, end) range of tracks overlapping the scrolled viewport, from the tracks' start offsets followed by the content's end.
        static void resolveVisibleRange(const std::vector<f32>& offsets, const f32 scroll, const f32 viewportExtent, uSize& outFirst, uSize& outEnd);

        /// @brief The start offsets of a list of tracks, followed by where the last one ends.
        static void resolveTrackOffsets(const std::vector<f32>& sizes, std::vector<f32>& outOffsets);

        void resizeTrackReadOnlyFlags();

        /// @brief Has each track variant take unset colors from the table's flavors' variant of the same index
        void followTrackFlavors();

        /// @brief Returns how many rows can be selected: the rows, or the columns in Column orientation.
        uSize getSelectableRowCount() const;

        /// @brief Drops the selection, its anchor and a pending double-click, without a signal, sized to the current rows.
        void resetSelection();

        /// @brief What a press in the content turned into once it moved.
        enum class PressGesture : u32
        {
            None,
            Pending,      // pressed, not yet past the drag threshold
            Band,         // drawing a selection band
            SelectionDrag // dragging the selected rows
        };

        /// @brief One key the table polls, so a press is taken once and holding it repeats at the system's rate.
        struct KeyRepeat
        {
            u32
                _Key { 0 },
                _PressCountSeen { 0 };
        };

        /// @brief Selects from a press on the given row, by the held Alt and Shift, and fires a double-click on a second press there.
        /// @param armsGesture Whether the press may become a band or a drag; not in an edited cell, where a drag marks text.
        void beginRowPress(const uSize row, const Vector2& point, const bool armsGesture);

        /// @brief A press on the content where no row is: drops the selection unless Alt is held, and arms a band.
        void beginEmptyPress(const Vector2& point);

        /// @brief Follows a press while it is held: past the drag threshold it becomes a band or a drag, and the release ends it.
        void followPress(const MouseState& mouse);

        /// @brief Scrolls by the frame's wheel while the mouse is over the table, and takes the parts it scrolled by, so a ScrollView around it doesn't scroll too. If scroll step is 0 it scrolls by notch
        void scrollByWheel(const PointerState& pointer, const MouseState& mouse);

        /// @brief Ends the press gesture without its release, emitting Cancelled for a drag.
        void cancelPress();

        /// @brief Selects the band's rows, added to the selection from before the press while Alt was held.
        void selectBandRows(const Vector2& point);

        /// @brief Scrolls while a band or a drag reaches past the rows, faster the farther the pointer is.
        /// @return Whether it scrolled; OnScrolled fired then.
        bool scrollTowardPointer(const Vector2& point);
        void drawSelectionBand();

        /// @brief Moves the selection by the keys, while the table has the keyboard and no cell is edited.
        void navigateByKeys();

        /// @brief Moves the selection to a row, extending it from the anchor with Shift, and scrolls it into view.
        void moveCursorTo(const uSize row, const bool extend);

        /// @brief Returns whether the key was pressed since the last call, or, when it repeats, whether the system repeated it this frame.
        static bool isKeyTriggered(KeyRepeat& key, const bool repeats);

        /// @brief Takes the press counts as seen, so keys pressed before the table had the keyboard do nothing.
        void syncKeyCounts();

        /// @brief Moves the edit with Tab and Shift+Tab: keeps the edited cell and opens the next or the previous editable text
        ///        cell in reading order, wrapping around. Without an edit, opens the cursor row's first or last editable cell
        void followTabKey();

        /// @brief Whether a press or Tab may edit the cell: a text cell, outside the read-only tracks of a selecting table
        bool isEditableTextCell(const uSize row, const uSize column) const;

        /// @brief The next or previous editable text cell after the given one in reading order, wrapping around. The given one
        ///        itself when no other is
        bool findTabTarget(const uSize fromRow, const uSize fromColumn, const bool backward, uSize& outRow, uSize& outColumn) const;

        /// @brief The first or last editable text cell of a selectable track: a row, or a column in Column orientation
        bool findEditableCellInTrack(const uSize track, const bool backward, uSize& outRow, uSize& outColumn) const;

        /// @brief Keeps the edit and opens the given cell with its whole text selected, selecting its row in a selecting table
        void tabToCell(const uSize row, const uSize column);

        /// @brief Scrolls so the cell shows along both axes, as far as it fits
        void scrollCellIntoView(const uSize row, const uSize column);

        /// @brief Grabs the line under the pointer for resizing on a press, follows it while the button is held, and lets go on
        ///        the release. Shows the resize cursor over a line. True while a resize takes the pointer, so nothing else does
        bool followTrackResize(const MouseState& mouse);

        /// @brief Finds the line after a track in a header under a window space point, among the tracks in view: a column's in
        ///        the column header, a row's in the row header, where they may be resized
        bool findResizeLineAt(const Vector2& point, bool& outIsColumn, uSize& outTrack) const;

        /// @brief Ends a resize, telling the slots when the track's size changed.
        void endTrackResize();

        /// @brief Finds the column header under a window space point, among the columns in view.
        bool findHorizontalHeaderAt(const Vector2& point, uSize& outColumn) const;

        /// @brief Returns whether a window space point lies in the content viewport, the table without its headers.
        bool isPointInContent(const Vector2& point) const;

        /// @brief Turns a window space point into content space: from the content's top-left, with the scroll, y running down.
        Vector2 toContentPoint(const Vector2& point) const;

        /// @brief The start offsets of the selectable tracks, rows or columns in Column orientation, followed by the content's end.
        const std::vector<f32>& getSelectableTrackOffsets() const;

        /// @brief The offset of a point along the selectable tracks in content space.
        f32 selectableAxisOf(const Vector2& contentPoint) const;

        static bool isAltHeld();
        static bool isShiftHeld();
        static bool isControlHeld();

        /// @brief Fires OnSelectionChanged only when the selection differs from the previous one.
        void emitSelectionChange(const RowFlags& previousFlags);

        /// @brief Returns the TableText of the cell currently being edited, or nullptr when no text cell is.
        TableText* getActiveTableText() const;

        /// @brief Opens a cell for editing: ends another cell's edit, takes the keys and binds the cell's text.
        void openEdit(const uSize row, const uSize column);

        /// @brief Opens a cell for editing from a press, with the caret where it landed.
        void beginEdit(const uSize row, const uSize column, const f32 worldX);

        /// @brief Ends the edit, keeping it or restoring the text it started from, and tells OnCellEditEnded.
        void endEdit(const EditEnd end);

        /// @brief Puts the text from before the edit back into the edited cell.
        void restoreEditedCell();

        /// @brief While a cell is edited, Enter keeps the edit and Escape cancels it.
        void followEditKeys();
        void drawCaretAndSelection();

        //TextEditor hooks: edits apply to whichever cell is active, and read-only is per track
        Text* getActiveText() const;
        void emitChange();

        bool isEditedTrackReadOnly() const;

        /// @brief The edited cell's bounds, so the caret and selection can't escape it
        TextEditArea getTextArea() const;

    //Elements
        Background _background { &_projection };
        Border _border { &_projection };
        TextEditor _editor;
        std::vector<BodyCell> _cells {}; //row after row, as many per row as there are columns
        std::vector<ShownText> _shownTexts {}; //the pooled texts drawing cells, about as many as fit in the view
        std::vector<std::unique_ptr<TableText>> _freeTexts {}; //the pool's texts not drawing a cell right now
        std::unique_ptr<TableCheckBox> _sharedCheckBox { nullptr }; //draws every checkbox cell, set from each right before
        std::unique_ptr<TableColor> _sharedColor { nullptr };       //draws every color cell the same way
        std::unique_ptr<TableImage> _sharedImage { nullptr };       //draws every image cell, each its own texture
        std::vector<TableCell>
            _horizontalHeaderCells {},
            _verticalHeaderCells {};
        std::unique_ptr<Plane>
            _highlightedBackgroundCell { nullptr },
            _trackColoringOverlay { nullptr },
            _cellColorPlane { nullptr },
            _cellImagePlane { nullptr };
        std::unique_ptr<Frame>
            _highlightedCellBorder { nullptr },
            _innerBorder { nullptr };
        CellCheckBox _cellCheckBox { &_projection }; //drawn by _sharedCheckBox in every checkbox cell
        std::vector<Vector4> _imagePlaneColors { Vector4(0.0f) }; //transparent, so the plane draws just its image; the plane only keeps a view of it
        std::vector<ITableWidget::TableWidgetTypeID> _rowWidgetTypes {};

    //Geommetry
        Vector3 _innerSize { 0.0f }; // the content viewport: the table's size minus whatever the enabled header bands take out of it
        std::vector<f32>
            _resolvedRowSizes {},
            _resolvedColumnSizes {},
            _rowOffsets {}, //where each row starts in content space, followed by where the last one ends
            _columnOffsets {}; //the same for the columns
        Vector2 _contentExtent { 0.0f };
        Vector2 _scrollPosition { 0.0f, 0.0f };
        Vector3 _checkBoxSize { _innerSize };

    // Design
        std::vector<TrackStyle> _trackStyles { TrackStyle {} }; //never empty
        CellStyle _cellStyle { [this]() { restyleTexts(); } };
        HeaderStyle _headerStyle { [this]() { restyleHeaderTexts(); } };
        f32
            _horizontalHeaderHeight { 30.0f },
            _verticalHeaderWidth { 60.0f },
            _checkBoxInnerPadding { 2.0f }, // box border -> checkmark
            _checkBoxPadding  { 4.0f },   // cell edge -> box edge
            _imagePadding { 4.0f };         // cell edge -> picture edge
        static constexpr f32 _widgetZOffset { 0.05f };

    // Logic
        std::vector<TrackDefinition>
            _rowDefinition {},
            _columnDefinition {};

    //Resizing tracks by their header lines
        ResizableTracks _resizableTracks { ResizableTracks::Columns | ResizableTracks::Rows };
        f32
            _minimumTrackSize { 12.0f },
            _resizeStartPointer { 0.0f }, //where along the axis the press began
            _resizeStartSize { 0.0f }; //the track's size when it was grabbed
        uSize _resizedTrack { 0 };
        bool
            _isResizingTrack { false },
            _isResizingColumn { false };
        static constexpr f32 _resizeGrabDistance { 4.0f }; //how far from a line, on either side, the pointer grabs it
        bool
            _displayHorizontalHeader { false },
            _displayVerticalHeader { false };
        HeaderPosition
            _horizontalHeaderPosition { HeaderPosition::Top },
            _verticalHeaderPosition { HeaderPosition::Left };
        TableOrientation _tableOrientation { TableOrientation::Row };
        uSize
            _displayedRows[2] { 0, 0 },
            _displayedColumns[2] { 0, 0 };   
        std::vector<bool> _trackReadOnlyFlags {};
        Signal<>
            _onTextChange,
            _onTextChangeAsync,
            _onColorChange,
            _onColorChangeAsync,
            _onCheckBoxChange,
            _onCheckBoxChangeAsync;

    // CheckBox interaction
        uSize
            _hoveredCheckBoxRow { 0 },
            _hoveredCheckBoxColumn { 0 };
        bool
            _hasHoveredCheckBox { false },
            _isHoveredCheckBoxHeld { false }; // the hovered box is being pressed, i.e. it draws in its Clicked colors

    // Track hover: the selectable track under the pointer draws in the Hover colors, and in the Clicked ones while pressed
        uSize _hoveredTrack { 0 };
        bool
            _hasHoveredTrack { false },
            _isHoveredTrackHeld { false };

    // Text interaction
        uSize
            _editRow { 0 },
            _editColumn { 0 };
        bool
            _hasEditCell { false },
            _isEditFromCode { false }, // EditCell started it, so a read-only track takes the edits
            _isEditOpenedDuringPress { false }; // EditCell ran while the button was down, by a button that clicks on press, so that press doesn't end the edit
        std::string _editStartText {}; // what Escape puts back
        KeyRepeat
            _editKeepKey { ._Key = PB_KEY_RETURN, ._PressCountSeen = 0 },
            _editCancelKey { ._Key = PB_KEY_ESCAPE, ._PressCountSeen = 0 },
            _tabKey { ._Key = PB_KEY_TAB, ._PressCountSeen = 0 };
        Signal<TrackIndex, EditEnd, std::string>
            _onCellEditEnded,
            _onCellEditEndedAsync;

    // Row selection
        RowSelection _rowSelection { RowSelection::None };
        RowFlags _selectedRowFlags {}; // one per selectable row
        uSize _dropTargetRow { 0 };
        bool _hasDropTargetRow { false };
        uSize
            _selectionAnchorRow { 0 }, // begin of Shift+click selection
            _lastPressedRow { 0 };
        bool
            _hasSelectionAnchor { false },
            _hasPendingDoubleClick { false }; // the last press can be the first of a double-click
        std::chrono::steady_clock::time_point _lastPressTime {};
        Signal<>
            _onSelectionChanged,
            _onSelectionChangedAsync;
        Signal<uSize>
            _onRowDoubleClicked,
            _onRowDoubleClickedAsync;

    // Press gestures
        PressGesture _pressGesture { PressGesture::None };
        Vector2
            _pressPoint { 0.0f }, // window space
            _pressContentPoint { 0.0f }, // content space
            _lastDragPoint { 0.0f };
        uSize _pressedRow { 0 };
        bool
            _canDragSelection { false }, // the press landed on a row selected before it, or on any row in Single selection
            _collapseOnRelease { false }, // a plain press on a selected row selects only that row once released without a drag
            _isSlowDoubleClickPending { false }; // the press is a slow double-click's second, if it is let go without a drag
        std::chrono::milliseconds
            _slowDoubleClickEarliest { 500 },
            _slowDoubleClickLatest { 1000 };
        Signal<uSize>
            _onRowSlowDoubleClicked,
            _onRowSlowDoubleClickedAsync;
        RowFlags _bandBaseFlags {}; // what the band adds to: the selection from before the press with Alt, nothing without
        Box _selectionBand { &_projection };
        std::chrono::steady_clock::time_point _lastAutoScrollTime {};
        f32 _wheelScrollStep { 20.0f }; //pixels per line of the wheel
        Signal<SelectionDragPhase, Vector2>
            _onSelectionDrag,
            _onSelectionDragAsync;
        static constexpr f32
            _dragThreshold { 5.0f }, // how far a press may move before it's a drag
            _autoScrollPixelsPerSecond { 15.0f },
            _autoScrollMaxPixelsPerSecond { 3000.0f };

    // Keyboard
        uSize _cursorRow { 0 }; // the row the keys move from
        bool
            _hasCursorRow { false },
            _hadKeyboardFocus { false },
            _hasFocusFromSelection { false }; //the confirm button opened the edit, so its end gives the keys back to the selection
        std::array<KeyRepeat, 6> _navigationKeys
        {{
            { ._Key = PB_KEY_UP, ._PressCountSeen = 0 },
            { ._Key = PB_KEY_DOWN, ._PressCountSeen = 0 },
            { ._Key = PB_KEY_PAGE_UP, ._PressCountSeen = 0 },
            { ._Key = PB_KEY_PAGE_DOWN, ._PressCountSeen = 0 },
            { ._Key = PB_KEY_HOME, ._PressCountSeen = 0 },
            { ._Key = PB_KEY_END, ._PressCountSeen = 0 }
        }};
        KeyRepeat
            _selectAllKey { ._Key = PB_KEY_A, ._PressCountSeen = 0 },
            _escapeKey { ._Key = PB_KEY_ESCAPE, ._PressCountSeen = 0 };

    // Headers and scrolling
        Signal<uSize>
            _onHorizontalHeaderClicked,
            _onHorizontalHeaderClickedAsync;
        Signal<uSize, f32>
            _onColumnResized,
            _onColumnResizedAsync,
            _onRowResized,
            _onRowResizedAsync;
        Signal<>
            _onScrolled,
            _onScrolledAsync;
    };
}