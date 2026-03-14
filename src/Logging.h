#pragma once

#include <spdlog/spdlog.h>

namespace vremap
{
    [[nodiscard]] spdlog::level::level_enum BuildDefaultLogLevel() noexcept;
    void ConfigureLogger(spdlog::level::level_enum a_level);
}
