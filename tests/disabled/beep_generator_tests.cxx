// Disabled suite: every SCENARIO below is commented out. Uncomment to re-enable
// (and register the file in tests/CMakeLists.txt).
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_message.hpp>
#include "BeepGenerator.hpp"
#include "FileSystem.hpp"

#include <cstdint>
#include <filesystem>
#include <string>


// SCENARIO("BeepGenerator produces a correctly-formatted stereo 16-bit WAV buffer")
// {
//     GIVEN("a sample rate")
//     {
//         static constexpr auto sample_rate = std::uint32_t{ 44'100 };

//         WHEN("generate_wav is called with the default beep settings")
//         {
//             const auto data = sound::BeepGenerator::generate_wav(sample_rate);

//             THEN("it starts with a RIFF/WAVE header")
//             {
//                 REQUIRE(data.size() > 44);
//                 REQUIRE(std::string(data.begin(), data.begin() + 4) == "RIFF");
//                 REQUIRE(std::string(data.begin() + 8, data.begin() + 12) == "WAVE");
//                 REQUIRE(std::string(data.begin() + 12, data.begin() + 16) == "fmt ");
//                 REQUIRE(std::string(data.begin() + 36, data.begin() + 40) == "data");
//             }

//             AND_THEN("the declared sample rate matches what was requested")
//             {
//                 const auto declared_sample_rate = static_cast<std::uint32_t>(data[24]) |
//                 (static_cast<std::uint32_t>(data[25]) << 8) | (static_cast<std::uint32_t>(data[26]) << 16) |
//                 (static_cast<std::uint32_t>(data[27]) << 24);

//                 REQUIRE(declared_sample_rate == sample_rate);
//             }

//             AND_THEN("the header declares 2 channels")
//             {
//                 const auto declared_channels =
//                 static_cast<std::uint16_t>(data[22]) | (static_cast<std::uint16_t>(data[23]) << 8);
//                 REQUIRE(declared_channels == 2);
//             }

//             AND_THEN("the data chunk length matches a 100ms stereo 16-bit clip")
//             {
//                 static constexpr auto expected_duration_ms = std::uint32_t{ 100 };
//                 static constexpr auto expected_channels = std::uint32_t{ 2 };
//                 const auto expected_samples = (sample_rate * expected_duration_ms) / 1'000U;
//                 const auto expected_data_bytes = expected_samples * expected_channels * sizeof(std::int16_t);

//                 REQUIRE(data.size() == 44U + expected_data_bytes);
//             }
//         }
//     }
// }

// SCENARIO("BeepGenerator writes the beep file through fs::FileSystem")
// {
//     GIVEN("a filesystem rooted in the current directory and a file that doesn't exist yet")
//     {
//         const auto filesystem = fs::FileSystem{ "." };
//         static constexpr auto sample_rate = std::uint32_t{ 44'100 };
//         const auto test_file = std::string{ "beep_test_output.wav" };

//         std::filesystem::remove(test_file);
//         REQUIRE_FALSE(filesystem.file_exists(test_file));

//         WHEN("ensure_beep_file is called")
//         {
//             const auto created = sound::BeepGenerator::ensure_beep_file(filesystem, test_file, sample_rate);

//             THEN("it reports success and the file now exists on disk")
//             {
//                 REQUIRE(created);
//                 REQUIRE(filesystem.file_exists(test_file));
//                 REQUIRE(std::filesystem::file_size(test_file) > 44);
//             }

//             AND_WHEN("ensure_beep_file is called again")
//             {
//                 const auto second_call_result = sound::BeepGenerator::ensure_beep_file(filesystem, test_file, sample_rate);

//                 THEN("it still reports success without needing to regenerate the file")
//                 {
//                     REQUIRE(second_call_result);
//                 }
//             }
//         }

//         std::filesystem::remove(test_file);
//     }
// }
