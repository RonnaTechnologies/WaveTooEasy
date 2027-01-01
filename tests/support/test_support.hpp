#pragma once

// Shared helpers for the host-side test suites: a fake Arduino clock and a
// JSON-file loader built on fs::FileSystem + reflect_json.

#include "../include/FileSystem.hpp"
#include "../include/reflect_json.hpp"

#include <ArduinoJson.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <thread>

inline auto millis() -> std::uint32_t
{
    using namespace std::chrono;
    static auto t_start = high_resolution_clock::now();
    const auto now = high_resolution_clock::now();
    return duration_cast<milliseconds>(now - t_start).count();
}

inline void delay(const std::uint32_t delay_ms)
{
    using namespace std::chrono;
    using namespace std::this_thread;
    sleep_for(milliseconds{ delay_ms });
}

constexpr auto t_10ms = 10;
constexpr auto t_1s = 1'000;

template <typename T>
std::optional<T> loadFromFile(const fs::FileSystem& filesystem, const std::string& path)
{
    const auto result = filesystem.read_file(path);
    if (!result.ok)
    {
        return std::nullopt;
    }

    JsonDocument doc;
    const auto err = deserializeJson(doc, result.data.data(), result.data.size());
    if (err)
    {
        return std::nullopt;
    }

    T parsed{};
    if (!reflect_json::read(doc.as<JsonVariantConst>(), parsed))
    {
        return std::nullopt;
    }

    return parsed;
}
