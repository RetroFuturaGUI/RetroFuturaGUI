#include "Lasagna.hpp"
#include "Surface.hpp"
#include <algorithm>
#include <optional>
#include <utility>

RetroFuturaGUI::Lasagna::Lasagna(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, const AxisDefinition& axisDefinition)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow), _axisDefinition(axisDefinition)
{
    _widgetTypeID = WidgetTypeID::Lasagna;
    _size = Vector3(_projection.GetResolution()._X, _projection.GetResolution()._Y, _projection.GetDepth());
    _position = Vector3(_size._X * 0.5f, _size._Y * 0.5f, 0.0f);

    if(_axisDefinition._RowDefinition.size() > _maxCountPerAxis)
        _axisDefinition._RowDefinition.resize(_maxCountPerAxis);

    if(_axisDefinition._ColumnDefinition.size() > _maxCountPerAxis)
        _axisDefinition._ColumnDefinition.resize(_maxCountPerAxis);

    if(_axisDefinition._LayerDefinition.size() > _maxCountPerAxis)
        _axisDefinition._LayerDefinition.resize(_maxCountPerAxis);

    buildCells();

    _debugBorder = std::make_unique<Frame>(&_projection);

    if(!_debugBorder)
        return;

    _debugBorder->SetPosition(Vector3(0.0f));
    _debugBorder->SetSize(Vector2());
    _debugBorder->SetRotation(Vector3(0.0f));
    _debugBorder->SetColors(_debugBorderColor);
    _debugBorder->SetBorderWidth(5.0f);
}

bool RetroFuturaGUI::Lasagna::RemoveWidget(std::string_view name)
{
    const std::optional<TrackIndex> index { findWidgetIndex(name) };

    if(!index)
        return false;

    LasagnaCell& origin { _lasagna[index->_Row][index->_Column][index->_Layer] };

    //Kept alive until the next Interact, since one of its own slots may be running right now
    _removedWidgets.push_back(std::move(origin._Widget));

    for(uSize r { index->_Row }; r < index->_Row + origin._RowSpan; ++r)
        for(uSize c { index->_Column }; c < index->_Column + origin._ColSpan; ++c)
            for(uSize l { index->_Layer }; l < index->_Layer + origin._LayerSpan; ++l)
                _lasagna[r][c][l]._SpanOccupied = false;

    origin._RowSpan = 1;
    origin._ColSpan = 1;
    origin._LayerSpan = 1;
    origin._SizingMode = SizingMode::FILL;
    origin._Show = true;
    resizeCells(); //the origin cell shrinks back from the span's size to its own
    return true;
}

void RetroFuturaGUI::Lasagna::ShowWidget(std::string_view name, const bool show)
{
    LasagnaCell* cell { findCell(name) };

    if(!cell)
        return;

    cell->_Show = show;
}

bool RetroFuturaGUI::Lasagna::IsWidgetShown(std::string_view name) const
{
    const LasagnaCell* cell { findCell(name) };

    if(!cell)
        return false;

    return cell->_Show;
}

RetroFuturaGUI::LasagnaCell* RetroFuturaGUI::Lasagna::findCell(std::string_view name)
{
    return const_cast<LasagnaCell*>(std::as_const(*this).findCell(name));
}

const RetroFuturaGUI::LasagnaCell* RetroFuturaGUI::Lasagna::findCell(std::string_view name) const
{
    const std::optional<TrackIndex> index { findWidgetIndex(name) };

    if(!index)
        return nullptr;

    return GetCell(*index);
}

std::optional<RetroFuturaGUI::TrackIndex> RetroFuturaGUI::Lasagna::findWidgetIndex(std::string_view name) const
{
    for(uSize row { 0 }; row < _lasagna.size(); ++row)
        for(uSize column { 0 }; column < _lasagna[row].size(); ++column)
            for(uSize layer { 0 }; layer < _lasagna[row][column].size(); ++layer)
            {
                const LasagnaCell& cell { _lasagna[row][column][layer] };

                if(cell._Widget && name == cell._Widget->GetName())
                    return TrackIndex { ._Row = row, ._Column = column, ._Layer = layer };
            }

    return std::nullopt;
}

bool RetroFuturaGUI::Lasagna::isPlacementFree(const CellPlacement& placement) const
{
    const u32
        rowSpan { 0 == placement._RowSpan ? 1 : placement._RowSpan },
        colSpan { 0 == placement._ColSpan ? 1 : placement._ColSpan },
        layerSpan { 0 == placement._LayerSpan ? 1 : placement._LayerSpan };

    if(_axisDefinition._RowDefinition.size() < placement._Row + rowSpan
    || _axisDefinition._ColumnDefinition.size() < placement._Column + colSpan
    || _axisDefinition._LayerDefinition.size() < placement._Layer + layerSpan)
        return false;

    for(uSize r { placement._Row }; r < placement._Row + rowSpan; ++r)
        for(uSize c { placement._Column }; c < placement._Column + colSpan; ++c)
            for(uSize l { placement._Layer }; l < placement._Layer + layerSpan; ++l)
                if(_lasagna[r][c][l]._SpanOccupied || _lasagna[r][c][l]._Widget)
                    return false;

    return true;
}

void RetroFuturaGUI::Lasagna::placeWidget(std::unique_ptr<IWidget> widget, const CellPlacement& placement)
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    const u32
        row { placement._Row },
        col { placement._Column },
        layer { placement._Layer },
        rowSpan { 0 == placement._RowSpan ? 1 : placement._RowSpan },
        colSpan { 0 == placement._ColSpan ? 1 : placement._ColSpan },
        layerSpan { 0 == placement._LayerSpan ? 1 : placement._LayerSpan };

    LasagnaCell& origin = _lasagna[row][col][layer];
    origin._RowSpan = rowSpan;
    origin._ColSpan = colSpan;
    origin._LayerSpan = layerSpan;
    origin._SizingMode = placement._SizingMode;
    origin._PaddingPixels = Vector3(placement._Padding, placement._Padding, 0.0f);
    origin._Widget = std::move(widget);

    for(uSize r { row }; r < row + rowSpan; ++r)
        for(uSize c { col }; c < col + colSpan; ++c)
            for(uSize l { layer }; l < layer + layerSpan; ++l)
                if(r != row || c != col || l != layer)
                    _lasagna[r][c][l]._SpanOccupied = true;

    updateSpanSize(origin, row, col, layer);

    const Vector3 topLeft { getTopLeftCorner() };

    origin._Widget->SetPosition(Vector3(topLeft._X + origin._PositionPixels._X + origin._SizePixels._X * 0.5f,
                                          topLeft._Y - origin._PositionPixels._Y - origin._SizePixels._Y * 0.5f,
                                          topLeft._Z + origin._PositionPixels._Z + origin._SizePixels._Z * 0.5f
                                        ));
    resizeWidget(origin);
}

RetroFuturaGUI::LasagnaCell* RetroFuturaGUI::Lasagna::GetCell(const TrackIndex& index)
{
    return const_cast<LasagnaCell*>(std::as_const(*this).GetCell(index));
}

const RetroFuturaGUI::LasagnaCell* RetroFuturaGUI::Lasagna::GetCell(const TrackIndex& index) const
{
    if(index._Row >= _lasagna.size()
    || index._Column >= _lasagna[index._Row].size()
    || index._Layer >= _lasagna[index._Row][index._Column].size())
        return nullptr;

    return &_lasagna[index._Row][index._Column][index._Layer];
}

RetroFuturaGUI::TrackIndex RetroFuturaGUI::Lasagna::GetTrackCounts() const
{
    return TrackIndex { ._Row = _axisDefinition._RowDefinition.size(),
                        ._Column = _axisDefinition._ColumnDefinition.size(),
                        ._Layer = _axisDefinition._LayerDefinition.size() };
}

void RetroFuturaGUI::Lasagna::Draw()
{
    //Back to front, the last layer first, so what lies in front blends over what lies behind it, an SVG too, which draws
    //without the depth test
    const uSize layerCount { _axisDefinition._LayerDefinition.size() };

    for(uSize fromBack { 0 }; layerCount > fromBack; ++fromBack)
    {
        const uSize layer { layerCount - 1 - fromBack };

        for(auto& row : _lasagna)
        {
            for(auto& column : row)
            {
                if(layer >= column.size())
                    continue;

                LasagnaCell& cell { column[layer] };

                if(_drawDebugLines)
                    drawDebugLines(cell);

                if(!cell._Widget || cell._SpanOccupied || !cell._Show)
                    continue;

                cell._Widget->DrawAtOpacity();
            }
        }
    }
}

void RetroFuturaGUI::Lasagna::interact()
{
    _removedWidgets.clear(); //no slot of theirs runs between frames
    _retiredCells.clear(); //nor a loop over them

    for(auto& row : _lasagna)
    {
        for(auto& column : row)
        {
            for(auto& cell : column)
            {
                                                         // A hidden cell's widget mustn't take input
                if(!cell._Widget || cell._SpanOccupied || !cell._Show)
                    continue;

                cell._Widget->Interact();
            }
        }
    }
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Lasagna::findSelectableChild()
{
    for(const auto& row : _lasagna)
    {
        for(const auto& column : row)
        {
            for(const auto& cell : column)
            {
                if(cell._SpanOccupied || !cell._Show)
                    continue;

                if(IWidget* found { findSelectableIn(cell._Widget.get()) })
                    return found;
            }
        }
    }

    return nullptr;
}

void RetroFuturaGUI::Lasagna::update()
{
    for(auto& row : _lasagna)
    {
        for(auto& column : row)
        {
            for(auto& cell : column)
            {
                if(!cell._Widget || cell._SpanOccupied)
                    continue;

                cell._Widget->Update();
            }
        }
    }
}

void RetroFuturaGUI::Lasagna::ShowDebugLines(const bool show)
{
    _drawDebugLines = show;
}

bool RetroFuturaGUI::Lasagna::AreDebugLinesShown() const
{
    return _drawDebugLines;
}

void RetroFuturaGUI::Lasagna::applySize(const Vector3& size)
{
    _size = size;
    resizeCells();
    resizeAllWidgets();
    moveWidgets();
}


std::vector<std::string> RetroFuturaGUI::Lasagna::SetAxisDefinition(const AxisDefinition& axisDefinition)
{
    if(!axisDefinition.IsValid())
    {
        std::println("ERROR::LASAGNA::INVALID_AXIS_DEFINITION::{}", _name);
        return {};
    }

    if(axisDefinition._RowDefinition == _axisDefinition._RowDefinition
    && axisDefinition._ColumnDefinition == _axisDefinition._ColumnDefinition
    && axisDefinition._LayerDefinition == _axisDefinition._LayerDefinition)
        return {};

    const bool keepsTrackCounts
    {
        axisDefinition._RowDefinition.size() == _axisDefinition._RowDefinition.size()
        && axisDefinition._ColumnDefinition.size() == _axisDefinition._ColumnDefinition.size()
        && axisDefinition._LayerDefinition.size() == _axisDefinition._LayerDefinition.size()
    };
    _axisDefinition = axisDefinition;

    if(keepsTrackCounts) //only the sizes change, so the cells stay
    {
        resizeCells();
        resizeAllWidgets();
        moveWidgets();
        return {};
    }

    //New cells for the new tracks. The old ones stay until the next Interact, since a loop over them may be what called this
    _retiredCells.push_back(std::exchange(_lasagna, {}));
    buildCells();
    CellArray& previousCells { _retiredCells.back() };
    std::vector<std::string> removedNames {};

    for(uSize row { 0 }; row < previousCells.size(); ++row)
        for(uSize column { 0 }; column < previousCells[row].size(); ++column)
            for(uSize layer { 0 }; layer < previousCells[row][column].size(); ++layer)
            {
                LasagnaCell& cell { previousCells[row][column][layer] };

                if(!cell._Widget)
                    continue;

                const CellPlacement placement
                {
                    ._Row = static_cast<u32>(row),
                    ._Column = static_cast<u32>(column),
                    ._Layer = static_cast<u32>(layer),
                    ._SizingMode = cell._SizingMode,
                    ._RowSpan = cell._RowSpan,
                    ._ColSpan = cell._ColSpan,
                    ._LayerSpan = cell._LayerSpan,
                    ._Padding = cell._PaddingPixels._X
                };

                if(!isPlacementFree(placement)) //its cell or span reaches past the new last track
                {
                    removedNames.emplace_back(cell._Widget->GetName());
                    _removedWidgets.push_back(std::move(cell._Widget)); //kept alive until the next Interact, as RemoveWidget does
                    continue;
                }

                placeWidget(std::move(cell._Widget), placement);
                _lasagna[row][column][layer]._Show = cell._Show;
            }

    return removedNames;
}

const RetroFuturaGUI::AxisDefinition& RetroFuturaGUI::Lasagna::GetAxisDefinition() const
{
    return _axisDefinition;
}

std::vector<std::string> RetroFuturaGUI::Lasagna::SetColumnDefinition(std::vector<f32> columnDefinition)
{
    AxisDefinition axisDefinition { _axisDefinition };
    axisDefinition._ColumnDefinition = std::move(columnDefinition);
    return SetAxisDefinition(axisDefinition);
}

std::vector<std::string> RetroFuturaGUI::Lasagna::SetRowDefinition(std::vector<f32> rowDefinition)
{
    AxisDefinition axisDefinition { _axisDefinition };
    axisDefinition._RowDefinition = std::move(rowDefinition);
    return SetAxisDefinition(axisDefinition);
}

std::vector<std::string> RetroFuturaGUI::Lasagna::SetLayerDefinition(std::vector<f32> layerDefinition)
{
    AxisDefinition axisDefinition { _axisDefinition };
    axisDefinition._LayerDefinition = std::move(layerDefinition);
    return SetAxisDefinition(axisDefinition);
}

void RetroFuturaGUI::Lasagna::buildCells()
{
    _lasagna.resize(_axisDefinition._RowDefinition.size());

    for(std::vector<std::vector<LasagnaCell>>& row : _lasagna)
    {
        row.resize(_axisDefinition._ColumnDefinition.size());

        for(std::vector<LasagnaCell>& column : row)
            column.resize(_axisDefinition._LayerDefinition.size());
    }

    resizeCells();
}

void RetroFuturaGUI::Lasagna::applyPosition(const Vector3& position)
{
    _position = position;
    moveWidgets();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Lasagna::getTopLeftCorner() const
{
    // _position is the Lasagna's center, as it is for every other widget; cells run rightward and downward from the top-left
    return Vector3(_position._X - _size._X * 0.5f, _position._Y + _size._Y * 0.5f, _position._Z);
}

void RetroFuturaGUI::Lasagna::drawDebugLines(const LasagnaCell& cell)
{
    if(!_debugBorder)
        return;

    const Vector3 topLeft { getTopLeftCorner() };

    _debugBorder->SetPosition(Vector3(topLeft._X + cell._PositionPixels._X + cell._SizePixels._X * 0.5f, topLeft._Y - (cell._PositionPixels._Y + cell._SizePixels._Y * 0.5f), topLeft._Z + cell._PositionPixels._Z));
    _debugBorder->SetSize(cell._SizePixels.GetXY());
    _debugBorder->Draw();
}

void RetroFuturaGUI::Lasagna::updateSpanSize(LasagnaCell& originCell, const uSize row, const uSize column, const uSize layer)
{
    Vector3
        sizePixels { 0.0f },
        sizeNormalized { 0.0f };

    for(uSize r { 0 }; r < originCell._RowSpan; ++r)
    {
        sizePixels._Y += _lasagna[row + r][column][layer]._SizePixels._Y;
        sizeNormalized._Y += _lasagna[row + r][column][layer]._SizeNormalized._Y;
    }

    for(uSize c { 0 }; c < originCell._ColSpan; ++c)
    {
        sizePixels._X += _lasagna[row][column + c][layer]._SizePixels._X;
        sizeNormalized._X += _lasagna[row][column + c][layer]._SizeNormalized._X;
    }

    for(uSize l { 0 }; l < originCell._LayerSpan; ++l)
    {
        sizePixels._Z += _lasagna[row][column][layer + l]._SizePixels._Z;
        sizeNormalized._Z += _lasagna[row][column][layer + l]._SizeNormalized._Z;
    }

    originCell._SizePixels = sizePixels;
    originCell._SizeNormalized = sizeNormalized;
}

f32 RetroFuturaGUI::Lasagna::getLayerDepth(const uSize layer) const
{
    if(layer >= _axisDefinition._LayerDefinition.size())
        return _minimumLayerDepth;

    const f32 share { _axisDefinition._LayerDefinition[layer] * _size._Z };

    //A single layer has no neighbour to mix with, so it keeps its share, even none (a scene's root lies flat at depth 0)
    if(2 > _axisDefinition._LayerDefinition.size())
        return share;

    return std::max(share, _minimumLayerDepth);
}

void RetroFuturaGUI::Lasagna::resizeCells()
{
    //Layers that need more depth than the Lasagna has (each takes a pixel at least) reach forward by what's missing, rather
    //than back past it: nested in a flat cell, a back layer would otherwise lie behind what holds the Lasagna, such as a
    //Tab's background, and the depth test would hide it
    f32 layersDepth { 0.0f };

    for(uSize layer { 0 }; layer < _axisDefinition._LayerDefinition.size(); ++layer)
        layersDepth += getLayerDepth(layer);

    const f32 forward { std::max(layersDepth - _size._Z, 0.0f) };

    for(uSize row { 0 }; row < _axisDefinition._RowDefinition.size(); ++row)
    {
        for(uSize column { 0 }; column < _axisDefinition._ColumnDefinition.size(); ++column)
        {
            for(uSize layer { 0 }; layer < _axisDefinition._LayerDefinition.size(); ++layer)
            {
                f32
                    posX { 0.0f },
                    posY { 0.0f },
                    posZ { 0.0f };

                for(uSize i { 0 }; i < column; ++i)
                    posX += _axisDefinition._ColumnDefinition[i] * _size._X;

                for(uSize i { 0 }; i < row; ++i)
                    posY += _axisDefinition._RowDefinition[i] * _size._Y;

                for(uSize i { 0 }; i < layer; ++i)
                    posZ += getLayerDepth(i);

                posZ = forward - posZ; // Higher layer indices sit further from the camera (behind lower layers),

                _lasagna[row][column][layer]._PositionPixels = Vector3(posX, posY, posZ);
                _lasagna[row][column][layer]._PositionNormalized = Vector3(posX / _size._X, posY / _size._Y, posZ / _size._Z);
                _lasagna[row][column][layer]._SizePixels = Vector3(_axisDefinition._ColumnDefinition[column] * _size._X, _axisDefinition._RowDefinition[row] * _size._Y, getLayerDepth(layer));
                _lasagna[row][column][layer]._SizeNormalized = Vector3(_axisDefinition._ColumnDefinition[column], _axisDefinition._RowDefinition[row], _axisDefinition._LayerDefinition[layer]);
            }
        }
    }

    // Cells that were attached with a span merge their base sizes across the spanned range,
    // so this must run after every cell above has its up-to-date single-cell size.
    for(uSize row { 0 }; row < _axisDefinition._RowDefinition.size(); ++row)
    {
        for(uSize column { 0 }; column < _axisDefinition._ColumnDefinition.size(); ++column)
        {
            for(uSize layer { 0 }; layer < _axisDefinition._LayerDefinition.size(); ++layer)
            {
                LasagnaCell& cell = _lasagna[row][column][layer];

                if(1 < cell._RowSpan || 1 < cell._ColSpan || 1 < cell._LayerSpan)
                    updateSpanSize(cell, row, column, layer);
            }
        }
    }
}

void RetroFuturaGUI::Lasagna::resizeWidget(const LasagnaCell& cell)
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    if(!cell._Widget)
        return;

    const Vector3 filledSize { Vector3::Maximum(cell._SizePixels - cell._PaddingPixels * 2.0f, Vector3(0.0f)) };

    switch(cell._SizingMode)
    {
        case SizingMode::FILL:
            cell._Widget->SetSize(filledSize);
        break;
        case SizingMode::FILL_X:
            cell._Widget->SetSize(Vector3(filledSize._X, cell._Widget->GetSize()._Y, cell._Widget->GetSize()._Z));
        break;
        case SizingMode::FILL_Y:
            cell._Widget->SetSize(Vector3(cell._Widget->GetSize()._X, filledSize._Y, cell._Widget->GetSize()._Z));
        break;
        case SizingMode::FILL_Z:
            cell._Widget->SetSize(Vector3(cell._Widget->GetSize()._X, cell._Widget->GetSize()._Y, filledSize._Z));
        break;
        case SizingMode::FILL_XY:
            cell._Widget->SetSize(Vector3(filledSize._X, filledSize._Y, cell._Widget->GetSize()._Z));
        break;
        case SizingMode::FIXED:
        default:
        break;
    }
}

void RetroFuturaGUI::Lasagna::resizeAllWidgets()
{
    for(auto& row : _lasagna)
        for(auto& column : row)
            for(auto& cell : column)
                resizeWidget(cell);
}

void RetroFuturaGUI::Lasagna::moveWidgets()
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    const Vector3 topLeft { getTopLeftCorner() };

    for(auto& row : _lasagna)
        for(auto& column : row)
            for(auto& cell : column)
            {
                if(!cell._Widget)
                    continue;

                cell._Widget->SetPosition(Vector3(topLeft._X + cell._PositionPixels._X + cell._SizePixels._X * 0.5f,
                                                    topLeft._Y - cell._PositionPixels._Y - cell._SizePixels._Y * 0.5f,
                                                    topLeft._Z + cell._PositionPixels._Z + cell._SizePixels._Z * 0.5f
                                                ));
            }
}