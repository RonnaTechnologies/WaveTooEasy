// Disabled suite: every SCENARIO below is commented out. Uncomment to re-enable
// (and register the file in tests/CMakeLists.txt).
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_message.hpp>
#include "support/test_support.hpp"
#include "FileSystem.hpp"

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>


// SCENARIO("Sound files are parsed successfully")
// {
//     GIVEN("sound files names")
//     {
//         const auto dir = fs::FileSystem{ "../data" };
//         const auto list = dir.list_files();

//         std::unordered_map<std::uint8_t, std::unordered_map<std::uint8_t, std::string>> notes{};

//         for (const auto& file_name : list)
//         {
//             const auto slash_pos = static_cast<std::ptrdiff_t>(file_name.find_last_of('/'));
//             const auto name = std::string_view{ file_name.begin() + slash_pos + 1, file_name.end() - 4 };

//             const auto dash_pos = static_cast<std::ptrdiff_t>(name.find_first_of('-'));

//             const auto note_str = std::string_view{ name.begin(), name.begin() + dash_pos };
//             const auto index_str = std::string_view{ name.begin() + dash_pos + 1, name.end() };

//             std::uint8_t note{};
//             std::from_chars(note_str.data(), note_str.data() + note_str.size(), note);

//             std::uint8_t index{};
//             std::from_chars(index_str.data(), index_str.data() + index_str.size(), index);

//             notes[note][index] = file_name;
//         }

//         [[maybe_unused]] auto a = 1;
//     }
// }
