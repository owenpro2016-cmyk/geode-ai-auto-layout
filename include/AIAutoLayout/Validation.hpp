#pragma once

#include "AIAutoLayout/Layout.hpp"

#include <string>
#include <vector>

namespace aiauto {

struct ValidationIssue {
    std::string code;
    std::string message;
    std::string variantId;
    std::string itemId;
};

struct ValidationResult {
    bool valid = true;
    std::vector<ValidationIssue> issues;
};

ValidationResult validateLayoutSet(LayoutSet const& layouts);

} // namespace aiauto
