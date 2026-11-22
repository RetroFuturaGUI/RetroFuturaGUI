#pragma once

namespace RetroFuturaGUI
{
    /// @brief The base of a prefab's own code: the class Roux makes for a prefab whose markup declares <Slot>s (ColorSetupCode),
    ///        holding the slots its widgets' signals call. One object per placed prefab, owned by the Prefab (AdoptCode), so it
    ///        lives exactly as long as the prefab's widgets.
    class IPrefabCode
    {
    public:
        virtual ~IPrefabCode() = default;
    };
}
