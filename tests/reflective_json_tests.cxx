#include "config.hpp"
#include "reflect_json.hpp"
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <string>


SCENARIO("JSON serialization")
{
    const config::Params parameters{ .mode = config::Mode::Quiet, .beep_path = "/custom.wav", .beep_volume = 0.5F };

    std::string str;
    REQUIRE(reflect_json::serialize(parameters, str));

    config::Params params{};
    REQUIRE(reflect_json::deserialize(str, params));

    REQUIRE(params.mode == params.mode);
    REQUIRE(params.beep_path == params.beep_path);
    REQUIRE(params.beep_volume == params.beep_volume);
}


SCENARIO("JSON deserialization")
{
    const std::string json = R"({"mode":"Quiet"})";

    config::Params params{};
    REQUIRE(reflect_json::deserialize(json, params));

    REQUIRE(params.mode == config::Mode::Quiet);
    REQUIRE(params.beep_path == "/beep.wav");
    REQUIRE(params.beep_volume == config::default_beep_volume);
}

SCENARIO("JSON deserialization - default value and invalid enum handling")
{
    const std::string json = R"({"mode":"Default"})";

    config::Params params{ .mode = config::Mode::Quiet };
    REQUIRE(reflect_json::deserialize(json, params));
    REQUIRE(params.mode == config::Mode::Default);

    const std::string invalid_enum_json = R"({"mode":"UnknownMode"})";
    params.mode = config::Mode::Quiet;
    REQUIRE_FALSE(reflect_json::deserialize(invalid_enum_json, params));
    REQUIRE(params.mode == config::Mode::Quiet);
}
