#pragma once
#include "BackgroundWork.hpp"
#include "Clipboard.hpp"
#include "DragDrop.hpp"
#include "DialogKit.hpp"
#include "FileSystem.hpp"
#include "FileTransfer.hpp"
#include "FileUndoHistory.hpp"
#include "ISceneHost.hpp"
#include "Lasagna.hpp"
#include "Popup.hpp"
#include "Table.hpp"
#include "TableScrollBars.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#include "Definitions.hpp"

namespace RetroFuturaGUI
{
    class CheckBox;
    class ComboBox;

#if defined(__cpp_lib_chrono) && 201907L <= __cpp_lib_chrono
    using FileTimeZone = const std::chrono::time_zone*;
    using FileTimeZoneInfo = std::chrono::sys_info;
#else
    /// @brief A standard library without the time zone database (Android's libc++). The C library's local time stands in
    struct FileTimeZoneInfo
    {
        std::chrono::sys_seconds
            begin {},
            end {}; //as long as begin, so every time is looked up again
        std::chrono::seconds offset { 0 };
    };

    using FileTimeZone = const FileTimeZoneInfo*; //non-null for the C library's local time, nullptr for UTC
#endif

    /// @brief A popup that browses the file system and closes with the chosen paths, UTF-8 encoded. Connect to OnResult and
    ///        OnDismiss, call Open with the features it offers, then hand it to Window::PushPopup. WriteFile and Folder close
    ///        with one path.
    /// @bechaml popup File
    class FileExplorer final : public Popup<std::vector<std::string>>, protected DialogKit
    {
    public:
        /// @brief What Open sets up, combined with |. A feature not in the mask is off: it has no button and no key.
        enum class FileExplorerFlags : u32
        {
            SingleFile = 0,
            MultiFile = 1,
            Folder = 1 << 1,
            WriteFile = 1 << 2,
            ShowHiddenFiles = 1 << 3,
            ShowFileExtensions = 1 << 4,
            Thumbnails = 1 << 5,
            ImagePreview = 1 << 6,
            MediaPreview = 1 << 7, //audio and video metadata, cover art, the frame from 10% in
            NewFolder = 1 << 8,
            Rename = 1 << 9,
            Delete = 1 << 10, //to the recycle bin
            DeletePermanently = 1 << 11, //Shift+Delete, after a confirmation
            CopyAndMove = 1 << 12, //cut, copy, paste
            DragAndDrop = 1 << 13,
            Undo = 1 << 14,
            AskOnNameClash = 1 << 15, //pasting asks Replace, Skip or Keep both; without it a clash keeps both
            SkipDeleteConfirmation = 1 << 16, //don't ask for permanent deletion
            Previews = ImagePreview | MediaPreview,
            FileOperations = NewFolder | Rename | Delete | CopyAndMove | DragAndDrop | Undo
        };

        friend constexpr FileExplorerFlags operator |(const FileExplorerFlags left, const FileExplorerFlags right)
        {
            return static_cast<FileExplorerFlags>(static_cast<u32>(left) | static_cast<u32>(right));
        }

        friend constexpr FileExplorerFlags operator &(const FileExplorerFlags left, const FileExplorerFlags right)
        {
            return static_cast<FileExplorerFlags>(static_cast<u32>(left) & static_cast<u32>(right));
        }

        /// @brief Returns whether every bit of flag is set in flags.
        static constexpr bool HasFlag(const FileExplorerFlags flags, const FileExplorerFlags flag)
        {
            return static_cast<u32>(flag) == (static_cast<u32>(flags) & static_cast<u32>(flag));
        }

        /// @brief One named choice in the filter box: { ._Name = "Audio", ._Extensions = ".mp3, .flac" }.
        struct FileFilter
        {
            std::string _Name {}; //UTF-8; empty shows the extensions instead
            std::string _Extensions {}; //written as Open's extensions; ".*" among them, or none, lists every file
        };

        /// @brief Creates the explorer's window, hidden until it is pushed, and leaves its GL context current.
        FileExplorer(std::string_view title, const i32 width, const i32 height);
        FileExplorer() = delete;
        FileExplorer(const FileExplorer&) = delete;
        FileExplorer(FileExplorer&&) = delete;
        auto operator =(const FileExplorer&) = delete;
        auto operator =(FileExplorer&&) = delete;
        ~FileExplorer() override; //where the preview pane's type is whole

        /// @brief Builds the explorer for the flags and lists the start folder. Call it once, then hand the explorer to
        ///        Window::PushPopup, which takes ownership of it.
        /// @param startPath UTF-8. A file opens its folder and, with WriteFile, fills in its name. Empty, or a folder that can't be
        ///        listed, starts in the working directory.
        /// @param extensions The file types listed, comma-separated: ".cpp, .hpp, .mp3". Any case, the dot may be left out. ".*"
        ///        lists every file. The filter box offers all of them together, selected, then each one alone, and "All files"
        ///        when ".*" is among them.
        /// @return false when the explorer has no window, Open was called before, or more than one mode is set
        bool Open(std::string_view startPath, const FileExplorerFlags flags, std::string_view extensions = ".*");

        /// @brief Open with named file types: each filter is one choice in the filter box, the first one selected, and only
        ///        these are offered. Without any, every file is listed.
        bool Open(std::string_view startPath, const FileExplorerFlags flags, const std::vector<FileFilter>& filters);

        /// @brief Sets the font every text in the explorer uses; table rows grow with its size. Fonts hold only the code points
        ///        they were loaded with, so names in other scripts, like Japanese, need a font set the app loaded or extended
        ///        with those blocks (FontManager::LoadFont, ExtendFontset). The explorer adds Latin-1 itself. Arial at 18 points when
        ///        not set. Call before Open.
        void SetFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight);

        /// @brief Returns the font size in the given unit.
        f32 GetFontSize(const FontSizeUnit sizeUnit) const;

    private:
        using Entry = PlatformBridge::FileSystem::Entry;

        /// @brief The one mode Open's flags pick.
        enum class Mode : u32
        {
            SingleFile,
            MultiFile,
            Folder,
            WriteFile
        };

        /// @brief One filter box choice, its extensions as native paths with the dot. No extensions lists every file.
        struct Filter
        {
            std::string _Name {};
            std::vector<std::filesystem::path> _Extensions {};
        };

        /// @brief The column the list is sorted by. A click on a header picks it; a second click on the same one reverses the order.
        enum class SortColumn : u32
        {
            Name,
            Size,
            Modified,
            Type
        };

        /// @brief One shown entry's sort keys, taken once per sort, since a path takes its name apart again on every comparison.
        struct SortKey
        {
            std::filesystem::path::string_type _Name {};
            std::string _Type {};
            uSize _Index { 0 }; //into _shownEntries
        };

        using LocalZone = FileTimeZone;
        using LocalZoneInfo = FileTimeZoneInfo;

        /// @brief Turns file times into local time. Each offset lookup searches the time zone database, so the last offset is
        ///        kept for as long as the times fall in the span it holds for.
        struct LocalClock
        {
            LocalZone _Zone { nullptr }; //nullptr: UTC
            LocalZoneInfo _Info {};
            bool _HasInfo { false };
        };

        /// @brief A key the explorer takes while the list has the keyboard, each press once.
        struct KeyPress
        {
            u32
                _Key { 0 },
                _PressCountSeen { 0 };
        };

        class NamePrompt;
        class ConfirmPrompt;
        class ClashPrompt;
        class FilePreview;
        class ThumbnailCache;
        class StillCache;

        /// @brief What a file is, told by its extension, for the preview and the thumbnails.
        enum class FileKind : u32
        {
            Folder,
            Image,
            Audio,
            Video,
            Other
        };

        using ClashAnswer = FileTransfer::ClashAnswer;
        using ClashScope = FileTransfer::ClashScope;

        /// @brief What the running file operation is to the history: a new step, or an undo or redo of one.
        enum class TransferRole : u32
        {
            NewStep,
            Undo,
            Redo
        };

        /// @brief What a menu item does.
        enum class MenuAction : u32
        {
            NewFolder,
            Rename,
            Delete,
            DeletePermanently,
            Close,
            Undo,
            Redo,
            Cut,
            Copy,
            Paste,
            SelectAll,
            Thumbnails,
            Extensions,
            HiddenFiles
        };

        /// @brief How the list shows its rows, which the table's content is built for
        struct TableLook
        {
            std::vector<Table::TrackDefinition> _Columns {};
            f32 _RowHeight { 0.0f };
            bool _ShowsExtensions { false };

            bool operator ==(const TableLook&) const = default;
        };

        /// @brief What the worker lists and how it shows it. All copies, so the job never touches the explorer.
        struct ListingRequest
        {
            u64 _Generation { 0 };
            std::filesystem::path _Directory {};
            std::optional<std::vector<Entry>> _Entries {}; //listed before: shown again with other settings, without asking the disk
            Filter _Filter {};
            Mode _Mode { Mode::SingleFile };
            SortColumn _SortColumn { SortColumn::Name };
            bool
                _ShowsHidden { false },
                _IsSortDescending { false };
            TableLook _Look {}; //what the table's content is built for
        };

        /// @brief One shown entry's cells, written by the worker. Both names, so the Extensions switch only picks one.
        struct RowTexts
        {
            std::string
                _Name {},
                _ShortName {}, //without its extension; a folder keeps its name
                _Size {},
                _Modified {},
                _Type {};
        };

        /// @brief What the worker hands back: the folder's entries, the ones shown, sorted, and their cells.
        struct Listing
        {
            u64 _Generation { 0 };
            std::filesystem::path _Directory {};
            std::error_code _Error {};
            bool _IsListed { false };
            std::vector<Entry>
                _Listed {},
                _Shown {};
            std::vector<RowTexts> _Rows {}; //one per shown entry
            std::vector<FileKind> _Kinds {}; //one per shown entry, which its icon shows
            TableLook _Look {};
            Table::Content _Content {}; //the table's cells for _Look, built on the worker
        };

        /// @brief What the explorer does with a listing once it arrives.
        struct ListingIntent
        {
            std::vector<std::filesystem::path> _Fallbacks {}; //the folders to try next when this one can't be listed
            std::optional<uSize> _HistoryIndex {}; //Back and Forward: where in the history the folder is
            std::filesystem::path _WriteTarget {}; //the file WriteFile's address box named, confirmed once its folder shows
            std::vector<std::filesystem::path> _Select {}; //what to select once shown, a folder just made or a file just renamed
            bool
                _AddsToHistory { false },
                _KeepsView { false }; //the same folder again: the selection and the scroll position stay
        };

        /// @brief The listing on its way, the latest one asked for.
        struct PendingListing
        {
            std::filesystem::path _Directory {};
            ListingIntent _Intent {};
            std::chrono::steady_clock::time_point _Since {};
            bool _IsShowingProgress { false };
        };

        /// @brief The view's widgets the logic works with. The ViewHost owns them; a feature that is off leaves its widget null.
        struct ViewWidgets
        {
            MenuBar* _Bar { nullptr };
            Button
                * _Close { nullptr },
                * _Back { nullptr },
                * _Forward { nullptr },
                * _Up { nullptr },
                * _Stop { nullptr }, //shown while a file operation runs
                * _Ok { nullptr },
                * _Cancel { nullptr };
            TextBox
                * _Address { nullptr },
                * _Name { nullptr }; //WriteFile only
            ScrollView* _Places { nullptr };
            Table* _Files { nullptr };
            Slider* _Scroll { nullptr };
            ComboBox
                * _FileMenu { nullptr },
                * _EditMenu { nullptr }, //null when it would hold nothing
                * _ViewMenu { nullptr },
                * _PlacesMenu { nullptr }, //a narrow window's places, in place of the places panel
                * _Filter { nullptr };
            Label* _Status { nullptr };
        };

    //View
        /// @brief Builds the view's widgets, styled, placed and connected, for the mode and flags. Only a feature that is on gets
        ///        its widget.
        /// @return false when one of the widgets every mode needs couldn't be built
        bool buildView(ViewHost& host, std::string_view title);

        /// @brief The bar with the title and the close button, in a window of its own. None on the whole screen (Android), which
        ///        the system's status bar lies over. Cancel closes the explorer there
        /// @return false when the bar couldn't be built
        bool attachWindowBar(ViewHost& host, Lasagna& lasagna, const Surface& surface, std::string_view title, const glm::vec2& windowSize, ViewWidgets& built);

        /// @brief Gives a toggle the On accessor while it is on, so its scope's Button:on entry (the accent, by default) shows it
        ///        without "on"/"off" text. Off, it looks like the other buttons.
        static void styleToggle(Button& toggle, const bool isOn);

        /// @brief A vertical slider in the explorer's look that scrolls a table, unscrolled at the top: the list's and the
        ///        preview details'. Its range is set once the table's content is known
        static void styleScrollBar(Slider& slider, const f32 step);

        /// @brief Makes a ComboBox a menu: flat under its caption, one item per action, its list as wide as given.
        static void styleMenu(ComboBox& menu, std::string_view caption, std::span<const MenuAction> actions, const glm::vec3& size, const f32 listWidth, const ViewFont& font);

        /// @brief The size of one button in the places list, which the logic fills.
        static glm::vec3 placeButtonSize(const glm::vec2& windowSize, const ViewFont& font);

        /// @brief Size, Modified and Type wide enough for "1023.9 KB", a date with minutes and a short type in the font, each with the sort arrow in its header; Name takes the rest.
        ///        The icons' column comes first. Square for plain rows, as wide as a thumbnail with hasThumbnails. Where the list, listWidth wide, would leave Name less than
        ///        _nameMinimumFontSizes of the font, Type gives way first, then Size, then Modified. A column that gives way stays,
        ///        0 wide, so the columns keep their places
        static std::vector<Table::TrackDefinition> columnDefinition(const ViewFont& font, const bool hasThumbnails, const f32 listWidth);

        bool hasPreview() const;

        /// @brief Whether the window is too narrow for the places panel and the preview beside the files, as a phone's screen is.
        ///        The files then take the whole width, and the places go into a menu
        bool isNarrow() const;

    //Setup
        /// @brief Returns the mode the flags pick: the one mode bit set, or SingleFile without any.
        static Mode modeOf(const FileExplorerFlags flags);

        /// @brief What both Opens do once the filter box's choices are known.
        bool openWithFilters(std::string_view startPath, const FileExplorerFlags flags, std::vector<Filter>&& filters);

        /// @brief The filter box's choices for Open's extensions: all of them together, each one alone, and "All files" for ".*"
        ///        or when none is usable.
        static std::vector<Filter> filtersOf(std::string_view extensions);

        /// @brief The filter box's choices for named filters, "All files" when there are none.
        static std::vector<Filter> filtersOf(const std::vector<FileFilter>& fileFilters);

        /// @brief Splits Open's extensions at the commas into lowercase ".ext", without blanks or repeats. "*.mp3" and "mp3" become ".mp3".
        static std::vector<std::string> splitExtensions(std::string_view extensions);

        /// @brief The extensions as a filter box shows them: ".cpp, .hpp".
        static std::string joinedExtensions(const std::vector<std::filesystem::path>& extensions);

        /// @brief Loads a Unicode block into the font unless it has it: Latin-1 for accented names, Geometric Shapes for the sort
        ///        arrows. Only once, since extending again would replace the block.
        static void ensureFontBlock(const ViewFont& font, const u32 first, const u32 last);

        /// @brief Loads the Geometric Shapes block (the sort arrows) into every font the list shows. The names' scripts come from the app's character sets
        void ensureFontBlocks() const;

        /// @brief Works out the fonts the list's cells and header and the buttons show through the File scope over the explorer's
        ///        font, which the explorer measures its rows, columns and place buttons from.
        /// @return true when one of them changed.
        bool updateShownFonts();

        /// @brief Measures again from the fonts shown: the rows, the columns, the header, the scroll step, the place buttons and
        ///        the preview's details. Called when a scope or flavor changed them while the explorer is open.
        void relayoutForFonts();

        /// @brief Picks the table's selection mode and names the OK button.
        void applyMode();
        void addPlaces();
        void addPlaceButton(std::string_view text, const std::filesystem::path& place, const uSize index);

        /// @brief Adds a place to the window's places: a button in the places panel, or in a narrow window an item of the places menu
        void addPlace(std::string_view text, const std::filesystem::path& place, const uSize index);
        void addFilters();

    //Browsing
        /// @brief Opens the start folder, or the first of the working directory, home and the roots that can be listed.
        void navigateToStart(std::string_view startPath);

        /// @brief Has the folder listed and shown. When it can't be listed the explorer stays where it was and says why.
        void navigateTo(const std::filesystem::path& directory, const bool addToHistory);

        /// @brief Lists the open folder again, keeping the selection and the scroll position. Nothing while another listing is
        ///        on its way, since that one is newer.
        void relist();

        /// @brief Shows the listed entries again with the current Hidden files switch, filter and sort order, without asking the disk
        ///        While a listing is on its way, that one is asked for again with them instead.
        void showEntries();

        /// @brief Has the worker list a folder and show it; the listing arrives in update. Any listing asked for before is dropped.
        void requestListing(const std::filesystem::path& directory, ListingIntent&& intent);

        /// @brief Posts the job for a listing; the latest generation is the one shown.
        void postListing(ListingRequest&& request);

        /// @brief The listing request with the current settings.
        ListingRequest listingRequest(const std::filesystem::path& directory) const;

        /// @brief The worker's side: lists the folder unless the entries came along, then filters, sorts and formats them.
        static Listing makeListing(ListingRequest&& request, std::stop_token stop);

        /// @brief The main thread's side: shows a listing that arrived, unless a newer one was asked for since.
        void showListing(Listing&& listing);

        /// @brief Runs each frame from the scene's OnUpdate, also while the explorer sits under a prompt: takes arrived listings,
        ///        follows transfers and changes, and shows the thumbnails and the progress.
        void update();

        /// @brief Shows the listings that arrived since the last frame.
        void drainListings();

        /// @brief Lists the folder again once it changed: when the changes pause, or a second after the first at the latest,
        ///        so a long copy into it still shows its progress.
        void watchChanges();

        /// @brief Says "Opening" in the status line once a listing has taken long enough to notice.
        void showProgress();

        /// @brief The folder the list shows, or the one on its way, which Up goes above.
        const std::filesystem::path& getTargetDirectory() const;

        /// @brief Fills the list with the shown rows' texts, as the worker wrote them, building the table's content here
        void fillTable();

        /// @brief Fills the list with content built for the current look, on the worker for a listing. The cells it replaces are
        ///        freed on the worker too, since a big folder's take a while
        void fillTable(Table::Content&& content);

        /// @brief The look the list has now, which a listing's content is built for
        TableLook tableLook() const;

        /// @brief The table's tracks and texts for the rows, on any thread. The icons' column stays empty for the main thread. A
        ///        stop leaves the rest of the rows empty, for a listing nobody waits for anymore
        static Table::Content makeTableContent(const std::vector<RowTexts>& rows, const TableLook& look, std::stop_token stop);

        /// @brief Sets the note the status line shows while no message is up: "Opening Music...", why the list is empty, or "3
        ///        selected" in MultiFile.
        void updateStatusNote();

        /// @brief Has the preview pane show the selected rows' entries.
        void showPreview();

        /// @brief Shows the message in the status line, or the note while there is none.
        void showStatus();

        /// @brief Names the columns, the sort column with ▲ or ▼ for its direction.
        void updateHeaderTexts();

        /// @brief The paths of the selected rows.
        std::vector<std::filesystem::path> getSelectedPaths() const;

        /// @brief Selects the rows showing the given paths, and scrolls the first into view.
        void selectPaths(const std::vector<std::filesystem::path>& paths, const bool emitSignal);

        /// @brief The name the list shows. Without its extension while the Extensions switch is off. Folders keep theirs
        static const std::string& displayName(const RowTexts& texts, const bool showsExtensions);

        /// @brief Writes the names again after the Extensions switch changed, leaving the selection and scroll position alone
        void updateNameColumn();

        /// @brief The side of the icons in the first column: the row less the margins
        i32 getListIconSide() const;

        /// @brief The rows' height: taller while thumbnails show.
        f32 getListRowHeight() const;

        /// @brief Gives the rows in view their thumbnails, made on the first use.
        void showThumbnails();

        /// @brief Has the slider step a row, which thumbnails make taller. _filesScrollBars moves it with the list
        void updateScrollSlider();

        /// @brief Keeps the list and its slider in step, once a frame
        void followScrollSlider();
        void updateNavigationButtons();

        /// @brief Shows a message in the status line: an error, an outcome or a question. It stays until the next one, until
        ///        another folder is opened, or until the user selects other rows. Empty takes it down.
        void setStatus(std::string_view text);
        const Filter& getCurrentFilter() const;

    //Closing
        void openSelectedFiles();
        void openSelectedFolder();

        /// @brief Returns the file the name box names in the current folder, the filter's extension added when it has none.
        std::filesystem::path getNameBoxTarget() const;

        /// @brief Closes with the file to write, after asking once when it exists already.
        void confirmWrite(const std::filesystem::path& target);

        /// @brief Takes back the question whether to replace a file, since the name it was about changed.
        void disarmReplace();
        void closeWith(const std::vector<std::filesystem::path>& paths);
        std::string_view getOkButtonText() const;

    //New folder and Rename
        /// @brief Asks for the new folder's name, a free one filled in, and makes the folder in the open folder.
        void askNewFolderName();

        /// @brief Makes a folder in the open folder and selects it once it shows.
        void createFolder(std::string_view name);

        /// @brief Starts editing the selected row's name in the list. With extensions shown only the name before the extension
        ///        is selected, so typing keeps it.
        void startRename();

        /// @brief Renames the file the edit started on to what the edit left in its cell, and selects it once it shows.
        void finishRename(std::string_view text);

        /// @brief Returns whether a typed name can name a file in a folder; says why not in the status line.
        bool isValidName(std::string_view name);

        /// @brief The number of code points in UTF-8 text, which is what a text box counts in.
        static uSize codePointCount(std::string_view text);

        /// @brief Makes a prompt the top popup over the explorer, its window holding the keys, and gives them back to the list
        ///        once it's dismissed.
        template<typename Prompt>
        Prompt* pushPrompt(std::unique_ptr<Prompt> prompt);

        /// @brief Gives the keys back to the list, after a prompt or an edit.
        void giveKeysToList();

    //Deleting and transfers
        /// @brief Moves the selected items to the recycle bin. Those the bin can't take are asked about, to delete them for good.
        void deleteSelected();

        /// @brief Deletes items for good, after asking unless SkipDeleteConfirmation is set.
        void askDeletePermanently(std::vector<std::filesystem::path>&& paths);

        /// @brief Puts the selected items on the clipboard, to be copied or moved where they are pasted, here or in the system's
        ///        file manager.
        void putSelectedOnClipboard(const PlatformBridge::Clipboard::FileOperation operation);

        /// @brief Copies or moves the files on the clipboard into the open folder. A folder pasted into itself is refused.
        void pasteFromClipboard();

        /// @brief Runs each frame from update: the Paste item follows what the clipboard holds, which other programs change too.
        void followClipboard();

    //Drag and drop
        /// @brief Follows a drag of the selected rows: marks the folder row or place a drop would go into and says "Move to Music"
        ///        or "Copy to Music", hands the drag to the system once the pointer leaves the window, and moves or copies on the
        ///        drop.
        void on_filesTable_selectionDrag(const Table::SelectionDragPhase phase, const glm::vec2& point);

        /// @brief Takes files dropped on the explorer's window from another program: copies them into the folder under the
        ///        pointer, or the open one, and moves them with Shift held. Rows dragged out and dropped back are taken as a drag
        ///        inside.
        void on_window_filesDropped(const std::vector<std::string>& texts, const glm::vec2& point);

        /// @brief Has the explorer's window take files dragged onto it from any program while they hover. The folder row or place
        ///        a drop would go into is marked, the cursor shows a move or a copy, and the drop moves them (the same drive, or
        ///        Shift) or copies them (another drive, or Ctrl) as Windows does. Where the platform can't, drops arrive once let
        ///        go, through on_window_filesDropped
        void takeDropsWhileHovering();

        /// @brief Stops taking drops while they hover, before the window goes.
        void stopTakingDrops();

        /// @brief Where files dragged over the window at the point (client pixels, y running downward) would go and what they
        ///        would do. Marks it, and for the drop keeps it for update. None where nothing takes them
        PlatformBridge::DragDrop::DropEffect followDropTarget(const std::vector<std::filesystem::path>& items, const int x, const int y, const PlatformBridge::DragDrop::DropKeys keys, const PlatformBridge::DragDrop::DropEffects allowed, const bool isDrop);

        /// @brief Copies or moves what was dropped since the last update, out of the system's drag loop the drop came in
        void takePendingDrop();

        /// @brief Whether both lists hold the same items, in any order
        static bool isSameItems(std::vector<std::filesystem::path> first, std::vector<std::filesystem::path> second);

        /// @brief The folder a drop at the point goes into: a folder row, or a place button, and with isOpenFolderTaken the open
        ///        folder anywhere else. Empty when there is none. A dragged item, and the open folder for rows dragged from it,
        ///        never are.
        std::filesystem::path dropFolderAt(const glm::vec2& point, const std::vector<std::filesystem::path>& dragged, const bool isOpenFolderTaken, std::optional<uSize>& rowOut, Button*& placeOut) const;

        /// @brief Marks where a drop would go: the folder row, the place button, or nothing when both are empty.
        void showDropTarget(const std::optional<uSize> row, Button* place);

        /// @brief Draws a place button in the accent colors while a drop would go into it, and in its own otherwise.
        static void markPlace(Button* place, const bool isMarked);

        /// @brief The window's size now, in the coordinates the widgets and the pointer use.
        glm::vec2 getWindowSize() const;

        /// @brief Whether dropping the items into the folder moves them: Shift moves and Ctrl copies, otherwise items move
        ///        within their volume and are copied onto another.
        static bool isDropMove(const std::vector<std::filesystem::path>& items, const std::filesystem::path& folder, const bool isShiftHeld, const bool isControlHeld);

        /// @brief Runs the system's drag of the dragged rows, from update once the pointer has left the window: away from the
        ///        table's handling of the press, since the system's drag loop blocks until the drop.
        void dragOut();

        /// @brief Copies or moves dropped or dragged items into a folder, unless a folder would go into itself or another
        ///        operation runs.
        void dropInto(std::vector<std::filesystem::path>&& items, const std::filesystem::path& folder, const bool isMove);

        /// @brief Takes the drop target's marks away and forgets the drag.
        void endDrag();

        /// @brief Undoes the newest step in the app's file history, whichever explorer did it: removes a new folder still empty,
        ///        renames back, sends copies to the recycle bin, moves items back, or restores them from the bin. What a Replace
        ///        put in the bin comes back once the item that replaced it is gone. The step then waits for Redo
        void undoLast();

        /// @brief Does the step undone last again: makes the folder, renames, copies or moves, replacing again what the step
        ///        replaced, or sends the items to the recycle bin. It goes back into the history for Undo
        void redoLast();

        /// @brief Adds a new step to the app's file history while Undo is on, which ends what Redo could do
        void recordUndoStep(const FileUndoHistory::Kind kind, std::vector<FileUndoHistory::Item>&& items);

        /// @brief Puts a step back into the history: one redone, or one an undo couldn't start
        void recordStepAgain(FileUndoHistory::Step&& step);

        /// @brief Runs a file operation on the transfer's thread, unless one runs already, and shows its progress.
        void startTransfer(FileTransfer::Request&& request);

        /// @brief Runs each frame from update: shows the progress, asks about a name clash, and takes the outcome once it ends.
        void followTransfer();

        /// @brief Says how the operation went, lists the folder again, and asks about the items the bin refused.
        void showTransferOutcome(FileTransfer::Outcome&& outcome);

        /// @brief Asks the user what to do about a name clash the transfer waits on. Closing the prompt stops the transfer.
        void askAboutClash(const FileTransfer::Clash& clash);

        /// @brief Shows the Stop button while an operation runs and hides it otherwise.
        void showStopButton(const bool isShown);

        /// @brief Closes the explorer, after asking while a file operation runs: confirmed, the operation stops after its current
        ///        chunk and the explorer closes once it has.
        void closeAfterAsking(std::function<void()>&& close);

        /// @brief Alt+F4 and the taskbar close the explorer through closeAfterAsking too.
        bool allowsSystemClose() override;

        /// @brief False: Escape ends an edit, stops a band or a drag, or cancels, which handleKeys decides
        bool dismissesOnEscape() const override;

        /// @brief "Copying 3 of 12: Song.mp3".
        static std::string progressText(const FileTransfer::Progress& progress);

        /// @brief "Moved 3 items to the recycle bin", "Can't copy Song.mp3: Access is denied." and so on. An undo's move reads "Moved Song.mp3 back"
        static std::string outcomeText(const FileTransfer::Outcome& outcome, const TransferRole role);

        /// @brief The row that takes the removed rows' place, so the keys go on from there: the first row after the first removed
        ///        one that is still there, or else the last one before it. Empty when none is left.
        std::vector<std::filesystem::path> rowAfterRemoved(const std::vector<std::filesystem::path>& removed) const;

        /// @brief "Song.mp3" for one item, "3 items" for more.
        static std::string itemsText(const std::vector<std::filesystem::path>& paths);

    //Menus
        /// @brief The actions of a menu's choices the explorer offers: those whose feature is on.
        std::vector<MenuAction> menuActionsOf(std::span<const MenuAction> choices) const;

        /// @brief Returns whether an action is on: its flag is set, or it needs none.
        bool isMenuActionOffered(const MenuAction action) const;

        /// @brief Returns whether an action can be done right now: Paste needs files on the clipboard, Rename one selected, and so on.
        bool isMenuActionAvailable(const MenuAction action) const;

        /// @brief Returns whether an action is both offered and available, which a key needs as much as a menu item.
        bool canDo(const MenuAction action) const;

        /// @brief Enables the menu items that can be done right now and disables the rest.
        void updateMenus();
        void runMenuAction(const MenuAction action);
        void selectAllRows();
        static std::string_view menuText(const MenuAction action);

        /// @brief Writes the View menu's items as what they would do now. "Show thumbnails", or "Hide thumbnails" while they show
        void updateViewMenu();

        /// @brief A View menu switch's item text. Plain Latin rather than a check mark, which the font an app loads may not have
        static std::string_view switchText(const MenuAction action, const bool isOn);

        /// @brief Whether a View menu switch is on
        bool isSwitchedOn(const MenuAction action) const;

        /// @brief Switches the thumbnail column on or off, keeping the selection and the rows in view
        void switchThumbnails();

        /// @brief Shows or hides the names' extensions
        void switchExtensions();

        /// @brief Lists or leaves out hidden files
        void switchHiddenFiles();

    //Keys
        /// @brief Takes the explorer's keys while the list has the keyboard: Enter, Backspace, Ctrl+Up, Ctrl+Left, Ctrl+Right,
        ///        Escape and F5. The list moves the selection itself. Runs each frame from the scene's OnInteract, before the list takes the keys.
        void handleKeys();

        /// @brief Selects the first name, from the selected row on, starting with what was typed into the list. Letters typed
        ///        within a pause of each other make one name to look for, and one letter typed again moves on to the next name
        ///        starting with it, as in the system's file manager. Case is ignored for A to Z, as in the sort order
        void jumpToTypedName(std::string_view typed);

        /// @brief Selects the next name matching what was typed so far and brings it into view
        void selectTypedName();

        /// @brief Enter: opens the one selected folder, otherwise does what OK does.
        void openFromKeyboard();

        /// @brief Returns whether the key was pressed since the last call.
        static bool wasPressed(KeyPress& key);

        /// @brief Takes the press counts as seen, so keys typed while a box had the keyboard do nothing.
        void syncKeys();

    //Slots
        void on_backButton_click();
        void on_forwardButton_click();
        void on_upButton_click();
        void on_addressTextBox_enterPressed();
        void on_placeButton_click(const std::filesystem::path& place);
        void on_placesMenu_itemClicked();
        void on_filesTable_selectionChanged();
        void on_filesTable_rowDoubleClicked(const uSize row);
        void on_filesTable_headerClicked(const uSize column);
        void on_fileMenu_itemClicked();
        void on_editMenu_itemClicked();
        void on_viewMenu_itemClicked();
        void on_filesTable_rowSlowDoubleClicked(const uSize row);
        void on_filesTable_cellEditEnded(const TrackIndex& index, const Table::EditEnd end, std::string_view text);
        void on_filterComboBox_indexChanged();
        void on_nameTextBox_textChanged();
        void on_okButton_click();
        void on_cancelButton_click();
        void on_stopButton_click();

    //Helpers
        /// @brief Sorts entries by a column, folders first whichever way the list runs.
        static void sortEntries(std::vector<Entry>& entries, const SortColumn column, const bool isDescending);

        /// @brief Folders first, then by the sort column in its direction, then by name.
        static bool isSortedBefore(const SortKey& left, const SortKey& right, const std::vector<Entry>& entries, const SortColumn column, const bool isDescending);

        /// @brief Digit runs compared as numbers ("Track 2" before "Track 10"), letters A to Z without case.
        static bool isNameBefore(const std::filesystem::path::string_type& left, const std::filesystem::path::string_type& right);
        static std::filesystem::path::value_type foldCase(const std::filesystem::path::value_type character);
        static bool matchesFilter(const std::filesystem::path& path, const Filter& filter);

        /// @brief Removes a trailing separator, so the parent of "C:\Users\" is "C:\", not "C:\Users".
        static std::filesystem::path normalizedDirectory(const std::filesystem::path& directory);
        static std::filesystem::path fromUtf8(std::string_view text);
        static std::string formatSize(const u64 size);

        /// @brief Writes a file time in local time, to the minute; in UTC when the clock has no zone.
        static std::string formatTime(const std::filesystem::file_time_type time, LocalClock& clock);

        /// @brief The local time zone, or nullptr when the system has no time zone database.
        static LocalZone getLocalZone();
        /// @brief "Folder", "File" without an extension, otherwise the extension as the file spells it: "png", "JPG".
        static std::string typeName(const Entry& entry);

        /// @brief The ASCII letters in lowercase, every other character as it is.
        static std::string lowerCase(std::string text);
        static FileKind fileKindOf(const Entry& entry);
        static std::string describeError(const std::error_code& error);

    //Settings
        ViewFont _font {}; //the built-in font of every text, which scopes and flavors override
        ViewFont
            _cellFont {}, //what the list's cells show, measured from
            _headerFont {},
            _buttonFont {};
        u32 _fontGeneration { 0 }; //the StylingManager's generation the shown fonts were worked out at
        uSize _explorerNumber { 0 }; //part of its scene's name, which the scene loader keys across every window
        i32
            _width { 0 },
            _height { 0 };
        FileExplorerFlags _flags { FileExplorerFlags::SingleFile };
        Mode _mode { Mode::SingleFile };

    //State
        ViewHost* _viewHost { nullptr }; //owned by the popup, through AddScene
        std::unique_ptr<FilePreview> _preview; //with ImagePreview or MediaPreview; its widgets are the view host's. No {}, which MSVC takes to need the whole type
        std::unique_ptr<TableScrollBars> _filesScrollBars; //the list and its slider, made with them
        std::unique_ptr<ThumbnailCache> _thumbnails; //made once thumbnails first show, since it runs a thread of its own
        std::shared_ptr<StillCache> _stills; //video stills the preview pane and the thumbnails share, with a preview pane only.
        std::unique_ptr<BackgroundWork> _listingWork { std::make_unique<BackgroundWork>(BackgroundWork::WhenDestroyed::CancelJob) }; //its jobs use only copies, so a stuck one is let go, its blocked listing call ended
        std::unique_ptr<BackgroundWork> _disposalWork { std::make_unique<BackgroundWork>(BackgroundWork::WhenDestroyed::WaitForJob) }; //frees the cells a big folder left, off the main thread
        u64 _listingGeneration { 0 }; //of the latest listing asked for; an older one that arrives is dropped
        std::optional<PendingListing> _pending {};
        std::optional<std::filesystem::path> _renamingPath {}; //the file whose name is being edited in the list
        FileTransfer _transfer {}; //copies, moves and deletes; stopped and joined when the explorer goes
        std::function<void()> _closeAfterTransfer {}; //the close the user confirmed while an operation ran, done once it has stopped
        std::vector<std::filesystem::path>
            _selectAfterTransfer {}, //a delete's: the row that takes the deleted ones' place
            _pastedCut {},           //the cut files being moved, taken off the clipboard once they are
            _draggedPaths {},        //the rows a drag carries
            _draggedOutPaths {};     //the rows the system's drag carried last, which may come back as a drop on the explorer
        std::vector<std::pair<Button*, std::filesystem::path>> _placeButtons {}; //owned by the places ScrollView
        std::vector<std::filesystem::path> _placesMenuTargets {}; //a narrow window's places menu: each item's place, in its order
        Button* _dropTargetPlace { nullptr }; //marked while a drag is over it
        std::chrono::steady_clock::time_point _draggedOutAt {};
        bool
            _isDraggingRows { false },
            _isDragOutPending { false }, //the pointer left the window; the system's drag starts from the next update
            _hasDraggedOut { false },    //the system ran the drag, so the release the table reports after it is no drop
            _isInDragOut { false },
            _isTakingDrops { false };
        struct PendingDrop
        {
            std::vector<std::filesystem::path> _Items {};
            std::filesystem::path _Folder {};
            bool _IsMove { false };
        };
        std::optional<PendingDrop> _pendingDrop {}; //dropped inside the system's drag loop, taken in the next update.
        bool _hadFilesOnClipboard { false };
        TransferRole _transferRole { TransferRole::NewStep };
        std::optional<FileUndoHistory::Step> _stepBeingUndone {}; //waits for Redo once its undo ends without a failure.
        std::string
            _statusMessage {}, //an error, an outcome or a question; stays until the folder changes, the user selects, or the next one
            _statusNote {};    //shown while there is no message
        bool
            _isAskingAboutClash { false },
            _isSelectingByCode { false }; //the explorer selects rows, which keeps the status message
        PlatformBridge::FileSystem::DirectoryWatcher _watcher {}; //the folder the list shows
        std::chrono::steady_clock::time_point
            _firstUnlistedChange {},
            _lastChange {};
        bool _hasUnlistedChange { false };
        ViewWidgets _widgets {};
        std::vector<Filter> _filters {};
        std::vector<MenuAction>
            _fileMenuActions {}, //item n of the File menu does _fileMenuActions[n]
            _editMenuActions {},
            _viewMenuActions {};
        std::filesystem::path
            _currentDirectory {},
            _replaceTarget {}; //the existing file the next OK overwrites
        std::vector<std::filesystem::path> _history {};
        uSize _historyIndex { 0 };
        std::vector<Entry>
            _listedEntries {}, //everything in the current folder
            _shownEntries {};  //what passes the Hidden files switch, mode and filter, sorted. Table row n shows _shownEntries[n]
        std::vector<RowTexts> _shownRows {}; //row n's texts, as the worker wrote them
        std::vector<FileKind> _shownKinds {}; //row n's kind, which its icon shows, as the worker found it
        SortColumn _sortColumn { SortColumn::Name };
        bool
            _showHidden { false },
            _showExtensions { false },
            _showThumbnails { false },
            _isReplaceArmed { false },
            _isSortDescending { false },
            _hadListFocus { false };
        std::filesystem::path::string_type _typedName {};
        std::chrono::steady_clock::time_point _typedAt {};
        KeyPress
            _enterKey { ._Key = PB_KEY_RETURN, ._PressCountSeen = 0 },
            _backspaceKey { ._Key = PB_KEY_BACKSPACE, ._PressCountSeen = 0 },
            _escapeKey { ._Key = PB_KEY_ESCAPE, ._PressCountSeen = 0 },
            _upKey { ._Key = PB_KEY_UP, ._PressCountSeen = 0 },
            _leftKey { ._Key = PB_KEY_LEFT, ._PressCountSeen = 0 },
            _rightKey { ._Key = PB_KEY_RIGHT, ._PressCountSeen = 0 },
            _refreshKey { ._Key = PB_KEY_F5, ._PressCountSeen = 0 },
            _renameKey { ._Key = PB_KEY_F2, ._PressCountSeen = 0 },
            _newFolderKey { ._Key = PB_KEY_N, ._PressCountSeen = 0 }, //with Ctrl and Shift
            _deleteKey { ._Key = PB_KEY_DELETE, ._PressCountSeen = 0 }, //with Shift deletes for good
            _copyKey { ._Key = PB_KEY_C, ._PressCountSeen = 0 },  //with Ctrl
            _cutKey { ._Key = PB_KEY_X, ._PressCountSeen = 0 },   //with Ctrl
            _pasteKey { ._Key = PB_KEY_V, ._PressCountSeen = 0 }, //with Ctrl
            _undoKey { ._Key = PB_KEY_Z, ._PressCountSeen = 0 },  //with Ctrl
            _redoKey { ._Key = PB_KEY_Y, ._PressCountSeen = 0 };  //with Ctrl

        inline static uSize
            _createdCount { 0 },
            _promptCount { 0 }; //part of each prompt's scene name, which the scene loader keys across every window

    //Design
        static constexpr uSize _viewColumnCount { 40 }; //every row shares the same 40 columns, so each row's split is a set of column spans
        inline static const AxisDefinition _viewAxis
        {
            ._RowDefinition = { 0.06f, 0.07f, 0.07f, 0.66f, 0.07f, 0.07f }, //bar, navigation, toolbar, places and files, options, buttons
            ._ColumnDefinition = std::vector<f32>(_viewColumnCount, 1.0f / static_cast<f32>(_viewColumnCount)),
            ._LayerDefinition = { 1.0f }
        };
        static constexpr uSize
            _fileColumnCount { 4 }, //name, size, modified, type
            _nameColumn { 1 };      //after the column of icons or thumbnails
        static constexpr f32
            _thumbnailColumnWidth { 72.0f },
            _thumbnailRowHeight { 64.0f },
            _iconMargin { 4.0f }, //between a row's icon and its cell's edges
            _nameMinimumFontSizes { 5.0f }; //about ten characters, the narrowest Name gets before other columns give way
        static constexpr std::chrono::milliseconds
            _progressDelay { 150 },    //a listing that takes longer says "Opening" meanwhile
            _relistQuietTime { 300 },  //the folder is listed again once its changes pause this long,
            _relistLongestWait { 1000 }; //or this long after the first change at the latest
        static constexpr uSize
            _placesColumnCount { 7 },   //of the 40: places 7, files 22, scrollbar 1, preview 10
            _filesColumnCount { 22 },
            _previewColumnCount { 10 }, //without a preview the files take its columns
            _menuColumnCount { 5 },     //a menu title's columns in the menu strip. Its caption and the arrow side by side, in the full font
            _narrowMenuColumnCount { 10 }, //in a narrow window, where four menus share the strip, Places among them
            _narrowMenuListColumnCount { 20 }, //an open menu's width there
            _menuListColumnCount { 9 }, //an open menu's width, enough for "Delete permanently"
            _statusColumnCount { 19 },  //the status line's columns beside the Stop button; it takes the Stop button's too without operations
            _stopColumnCount { 5 };
        static constexpr i32 _narrowWidth { 640 }; //in the layout's pixels: narrower, and the explorer has no panels beside the files
        static constexpr std::chrono::milliseconds _ownDropWindow { 2000 }; //a drop of the rows dragged out this soon after is their own
        static constexpr std::chrono::milliseconds _typingPause { 1000 }; //a letter typed later starts a new name to jump to
        static constexpr std::array<MenuAction, 5> _fileMenuChoices { MenuAction::NewFolder, MenuAction::Rename, MenuAction::Delete, MenuAction::DeletePermanently, MenuAction::Close };
        static constexpr std::array<MenuAction, 6> _editMenuChoices { MenuAction::Undo, MenuAction::Redo, MenuAction::Cut, MenuAction::Copy, MenuAction::Paste, MenuAction::SelectAll };
        static constexpr std::array<MenuAction, 3> _viewMenuChoices { MenuAction::Thumbnails, MenuAction::Extensions, MenuAction::HiddenFiles };
    };

    /// @brief What Window::OpenPopup(PopupTypes::File, ...) opens a FileExplorer with. Every field has a default, so a request
    ///        names only what it changes: FileExplorerRequest { ._Title = "Open image", ._Extensions = ".png, .jpg" }
    struct FileExplorerRequest
    {
        std::string _Title { "File Explorer" };
        glm::ivec2 _Size { 1000, 680 };
        std::string _StartPath {}; //UTF-8. Where navigation should start
        FileExplorer::FileExplorerFlags _Flags { FileExplorer::FileExplorerFlags::SingleFile };
        std::string _Extensions { ".*" }; //written as Open's extensions, used while there are no filters
        std::vector<FileExplorer::FileFilter> _Filters {}; //named file types, which replace the extensions when there are any
        std::string _FontFamily {};
        f32 _FontSize { 18.0f };
        FontSizeUnit _FontSizeUnit { FontSizeUnit::Points };
        PlatformBridge::Fonts::Slant _Slant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _Weight { PlatformBridge::Fonts::Weight::Normal };
    };
}