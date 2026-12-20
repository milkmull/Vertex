#pragma once

namespace vx {
namespace traits {

class nonesuch
{
    nonesuch() = delete;
    ~nonesuch() = delete;
    nonesuch(const nonesuch&) = delete;
    void operator=(const nonesuch&) = delete;
};

} // namespace traits
} // namespace vx
