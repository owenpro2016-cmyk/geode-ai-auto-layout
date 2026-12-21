#pragma once

#include "AIAutoLayout/Layout.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cstddef>
#include <optional>

namespace aiauto {

// Owns three validated, independent candidates and an explicit user selection.
// Loading a new response always clears the previous selection.
class PreviewSelection {
public:
    bool load(LayoutSet const& layouts);
    void clear();

    std::size_t candidateCount() const { return m_layouts.variants.size(); }
    LayoutDocument const* candidate(std::size_t index) const;
    bool select(std::size_t index);
    void clearSelection() { m_selectedIndex.reset(); }
    std::optional<std::size_t> selectedIndex() const { return m_selectedIndex; }
    LayoutDocument const* selected() const;

    ValidationResult const& validation() const { return m_validation; }

private:
    LayoutSet m_layouts;
    ValidationResult m_validation;
    std::optional<std::size_t> m_selectedIndex;
};

} // namespace aiauto
