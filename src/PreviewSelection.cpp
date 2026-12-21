#include "AIAutoLayout/PreviewSelection.hpp"

#include <utility>

namespace aiauto {

bool PreviewSelection::load(LayoutSet const& layouts) {
    m_selectedIndex.reset();
    m_layouts = layouts;
    m_validation = validateLayoutSet(m_layouts);
    if (!m_validation.valid) {
        m_layouts = {};
        return false;
    }
    return true;
}

void PreviewSelection::clear() {
    m_layouts = {};
    m_validation = {};
    m_selectedIndex.reset();
}

LayoutDocument const* PreviewSelection::candidate(std::size_t index) const {
    if (index >= m_layouts.variants.size()) return nullptr;
    return &m_layouts.variants[index];
}

bool PreviewSelection::select(std::size_t index) {
    if (index >= m_layouts.variants.size()) return false;
    m_selectedIndex = index;
    return true;
}

LayoutDocument const* PreviewSelection::selected() const {
    if (!m_selectedIndex) return nullptr;
    return candidate(*m_selectedIndex);
}

} // namespace aiauto
