#pragma once

#include "AIAutoLayout/Layout.hpp"
#include <matjson.hpp>
#include <string>

namespace aiauto {
struct LayoutParseResult {
    bool valid = false;
    LayoutSet layouts;
    std::string error;
};
LayoutParseResult parseLayoutSet(matjson::Value const& value);
}
