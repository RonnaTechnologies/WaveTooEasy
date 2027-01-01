#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include "FileSystem.hpp"
#include "config.hpp"
#include "reflect_json.hpp"
#include "support/test_support.hpp"

#include <ArduinoJson.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>


SCENARIO("Write config to a JSON file, then read it back")
{
    const std::string path = "test_config.json";
    fs::FileSystem filesystem{ "." };

    GIVEN("a Params struct serialized to JSON")
    {
        const config::Params params{ .mode = config::Mode::Quiet };

        std::string json;
        REQUIRE(reflect_json::serialize(params, json));

        const std::vector<std::uint8_t> bytes(json.begin(), json.end());

        WHEN("it is written to disk")
        {
            const bool written = filesystem.write_file(path, bytes);
            REQUIRE(written);

            THEN("the file exists and reading it back reproduces the same struct")
            {
                REQUIRE(filesystem.file_exists(path));

                const auto result = filesystem.read_file(path);
                REQUIRE(result.ok);

                JsonDocument readDoc;
                const auto readErr = deserializeJson(readDoc, result.data.data(), result.data.size());
                REQUIRE(readErr == DeserializationError::Ok);

                config::Params roundTripped{};
                REQUIRE(reflect_json::read(readDoc.as<JsonVariantConst>(), roundTripped));
                REQUIRE(roundTripped.mode == params.mode);
                REQUIRE(roundTripped.beep_path == params.beep_path);
                REQUIRE(roundTripped.beep_volume == params.beep_volume);
            }
        }
    }

    // cleanup (host-only; not part of the fs:: abstraction, which has no delete_file)
    std::filesystem::remove(path);
}

SCENARIO("Reading a non-existent JSON file reports failure, not a crash")
{
    fs::FileSystem filesystem{ "." };

    const auto result = filesystem.read_file("does_not_exist.json");

    REQUIRE_FALSE(result.ok);
    REQUIRE(result.data.empty());
}

SCENARIO("Deserialize config directly from a JSON file")
{
    const std::string path = "test_config_load.json";
    fs::FileSystem filesystem{ "." };

    GIVEN("a JSON file containing a valid Params object")
    {
        std::string json;
        REQUIRE(reflect_json::serialize(config::Params{ .mode = config::Mode::Quiet }, json));
        [[maybe_unused]] auto unused = filesystem.write_file(path, { json.begin(), json.end() });

        WHEN("loadFromFile is called")
        {
            const auto params = loadFromFile<config::Params>(filesystem, path);

            THEN("it returns the deserialized struct")
            {
                REQUIRE(params.has_value());
                REQUIRE(params->mode == config::Mode::Quiet);
            }
        }
    }

    std::filesystem::remove(path);
}

SCENARIO("loadFromFile returns nullopt when the file doesn't exist")
{
    fs::FileSystem filesystem{ "." };

    const auto params = loadFromFile<config::Params>(filesystem, "does_not_exist.json");

    REQUIRE_FALSE(params.has_value());
}

SCENARIO("loadFromFile returns nullopt when the file contains malformed JSON")
{
    const std::string path = "test_config_bad.json";
    fs::FileSystem filesystem{ "." };

    [[maybe_unused]] auto unused = filesystem.write_file(path, { '{', 'n', 'o', 't', ' ', 'j', 's', 'o', 'n' });

    const auto params = loadFromFile<config::Params>(filesystem, path);

    REQUIRE_FALSE(params.has_value());

    std::filesystem::remove(path);
}
