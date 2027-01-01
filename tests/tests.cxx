
#include <catch2/catch_all.hpp>
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../include/BeepGenerator.hpp"
#include "../include/FileSystem.hpp"
#include "../include/PlayersManager.hpp"
#include "../include/config.hpp"
#include "../include/reflect_json.hpp"

#include <ArduinoJson.h>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iterator>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>


static constexpr auto max_players = 10;
namespace Catch
{
    template <>
    struct StringMaker<proc::PlayerManager<max_players>::note_time>
    {
        static std::string convert(const proc::PlayerManager<max_players>::note_time& obj)
        {
            return "{note: " + std::to_string(obj.note) + ", velocity: " + std::to_string(obj.velocity) + "}";
        }
    };
} // namespace Catch

namespace
{

    auto millis() -> std::uint32_t
    {
        using namespace std::chrono;
        static auto t_start = high_resolution_clock::now(); // - milliseconds{ 1 };
        const auto now = high_resolution_clock::now();
        return duration_cast<milliseconds>(now - t_start).count();
    }

    void delay(const std::uint32_t delay_ms)
    {
        using namespace std::chrono;
        using namespace std::this_thread;
        sleep_for(milliseconds{ delay_ms });
    }

    constexpr auto _10ms = 10;
    constexpr auto _1s = 1'000;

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

} // namespace

SCENARIO("The millis() and delay() functions work as expected")
{
    static constexpr auto ref_delay_ms = std::uint32_t{ 5 };
    GIVEN("calling millis() returns a small value")
    {
        const auto t_start = millis();
        REQUIRE(t_start < ref_delay_ms);

        AND_GIVEN("a short delay")
        {
            delay(ref_delay_ms);

            AND_GIVEN("another call to millis()")
            {
                const auto t_stop = millis();

                THEN("the elapsed time is greater or equals the delay")
                {
                    const auto delta = t_stop - t_start;
                    REQUIRE(delta == ref_delay_ms);
                }
            }
        }
    }
}


SCENARIO("Player index selection works as expected")
{
    static constexpr auto max_players = 10;
    static constexpr auto velocity = 127;

    GIVEN("a MIDI note and a velocity")
    {
        const auto snare_note = std::uint8_t{ 36 };

        AND_GIVEN("a player manager")
        {
            auto player_manager = proc::PlayerManager<max_players>{ &millis };

            WHEN("a note is added to a free slot")
            {
                const auto index = player_manager.insert_note(snare_note, velocity);

                THEN("the note is given a slot")
                {
                    REQUIRE(index == 0);
                }
            }
        }
    }
}

SCENARIO("Add many notes to players manager")
{
    static constexpr auto max_players = 10;
    static constexpr auto snare_note = std::uint8_t{ 36 };
    static constexpr auto kick_note = std::uint8_t{ 38 };
    static constexpr auto velocity = std::uint8_t{ 127 };


    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };
        WHEN("two notes are added")
        {
            player_manager.set_duration(player_manager.insert_note(snare_note, velocity), _1s);
            player_manager.set_duration(player_manager.insert_note(kick_note, velocity), _1s);

            const auto& slots = player_manager.get_slots();
            const auto nb_busy_slots = std::ranges::count_if(slots, [](const auto& slot) { return slot.duration > 0; });

            THEN("there are two busy slots")
            {
                REQUIRE(nb_busy_slots == 2);
            }
        }
    }
}

SCENARIO("Can add a new slot, when a slot has been freed")
{
    static constexpr auto max_players = 10;
    static constexpr auto start_note = std::uint8_t{ 36 };
    static constexpr auto velocity = 127;

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };
        WHEN("all slots are busy")
        {
            for (std::size_t i = 0; i < max_players; ++i)
            {
                player_manager.insert_note(start_note + i, i + 1);
                delay(_10ms);
            }

            AND_WHEN("enough time is spent to free a slot")
            {
                delay(_10ms);
                THEN("a new slot can be inserted")
                {
                    REQUIRE(player_manager.insert_note(40, velocity) == 0);
                }
            }
        }
    }
}

SCENARIO("Cannot add a new slots, when all slots are busy")
{
    static constexpr auto max_players = 10;
    static constexpr auto start_note = std::uint8_t{ 36 };
    static constexpr auto last_note = std::uint8_t{ 40 };
    static constexpr auto velocity = std::uint8_t{ 127 };

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };
        WHEN("all slots are busy")
        {
            for (std::size_t i = 0; i < max_players; ++i)
            {
                player_manager.set_duration(player_manager.insert_note(start_note + i, i + 1), _1s);
            }

            THEN("a new slot cannot be added")
            {
                REQUIRE(player_manager.insert_note(last_note, velocity) == -1);
            }
        }
    }
}

SCENARIO("Can force-add a new slot when all slots are busy")
{
    static constexpr auto max_players = 10;
    static constexpr auto start_note = std::uint8_t{ 36 };

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        AND_GIVEN("all slots are  busy")
        {
            for (std::size_t i = 0; i < max_players; ++i)
            {
                player_manager.set_duration(player_manager.insert_note(start_note + i, 50 - i), 200 + 10 * i);
                delay(_10ms);
            }

            WHEN("a new slot is added forcefully")
            {

                const auto index = player_manager.insert_note(40, 100, true);

                THEN("the slot is attributed")
                {
                    REQUIRE(index >= 0);
                }
            }
        }
    }
}


SCENARIO("Add to correct slot when all slots are busy")
{
    static constexpr auto max_players = 10;
    static constexpr auto target_note = std::uint8_t{ 40 };

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };
        AND_GIVEN("all slots are  busy")
        {
            for (std::size_t i = 0; i < max_players; ++i)
            {
                player_manager.set_duration(player_manager.insert_note(36 + i, 50 - i), 2000 + 20 * i);
                delay(_10ms);
            }

            delay(_10ms);

            WHEN("a slot is inserted forcefully")
            {

                const auto& slots = player_manager.get_slots();
                const auto* const target_note_it =
                std::ranges::find_if(slots, [&](const auto& slot) { return slot.note == target_note; });

                REQUIRE(target_note_it != slots.cend());

                const auto target_note_index = std::distance(slots.cbegin(), target_note_it);

                const auto index = player_manager.insert_note(target_note, 127, true);

                THEN("the slot is inserted at the correct index")
                {
                    REQUIRE(target_note_index == index);
                }
            }
        }
    }
}

SCENARIO("Velocity-based priority when too many slots are busy")
{
    static constexpr auto note = std::uint8_t{ 36 };
    static constexpr auto max_velocity = std::uint8_t{ 127 };

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        AND_GIVEN("all slots are busy with the same note")
        {
            for (std::size_t i = 0; i < max_players; ++i)
            {
                player_manager.set_duration(player_manager.insert_note(note, max_velocity - i * 10), _10ms * 13);
                delay(_10ms);
            }

            WHEN("one more slot is added")
            {
                const auto now = millis();
                const auto& slots = player_manager.get_slots();
                CAPTURE(slots);

                const auto get_priority = [now](const auto& slot) -> float
                {
                    const auto start_impulse = std::uint32_t{ slot.velocity } * std::uint32_t{ slot.duration };
                    const auto elapsed_impulse = (now - slot.start_time) * std::uint32_t{ slot.velocity };
                    return static_cast<float>(start_impulse) - static_cast<float>(elapsed_impulse);
                };

                const auto* const min_priority_slot_it =
                std::ranges::min_element(slots, [&](const auto& lhs, const auto& rhs)
                                         { return get_priority(lhs) < get_priority(rhs); });

                const auto expected_index = std::distance(slots.cbegin(), min_priority_slot_it);
                const auto index = player_manager.insert_note(note, 127, true);

                THEN("the slot is inserted at the position with lowest priority (velocity × remaining_time)")
                {
                    REQUIRE(expected_index == index);
                }
            }
        }
    }
}

SCENARIO("Edge case: All same notes have expired")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with expired same notes and active different notes")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        // Add same notes that will expire
        for (std::size_t i = 0; i < 3; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note, 100), _10ms * 5);
            delay(_10ms);
        }

        // Add different notes that are still active
        for (std::size_t i = 0; i < 7; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i + 1, 80), _10ms * 100);
            delay(_10ms);
        }

        // Wait for same notes to expire
        delay(_10ms * 10);

        WHEN("inserting the same note again")
        {
            const auto now = millis();
            const auto& slots_before = player_manager.get_slots();

            // Verify there are free slots
            const auto free_count =
            std::count_if(slots_before.begin(), slots_before.end(), [now](const auto& slot)
                          { return static_cast<std::int32_t>(slot.start_time + slot.duration - now) <= 0; });

            REQUIRE(free_count >= 3); // At least 3 expired slots

            const auto index = player_manager.insert_note(note, 120, false); // Don't force

            THEN("it should use a free slot without forcing")
            {
                REQUIRE(index >= 0);
                const auto& slots_after = player_manager.get_slots();
                REQUIRE(slots_after[index].note == note);
                REQUIRE(slots_after[index].velocity == 120);
            }
        }
    }
}

SCENARIO("Edge case: Same note but all have higher priority than incoming")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with high-priority same notes")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        // Fill with high velocity same notes (just started, lots of remaining time)
        for (std::size_t i = 0; i < max_players; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note, 127, true), _10ms * 100);
            delay(_10ms);
        }

        WHEN("inserting a low velocity same note")
        {
            const auto now = millis();
            const auto& slots_before = player_manager.get_slots();

            const auto get_priority = [now](const auto& slot) -> float
            {
                const auto start_impulse = std::uint32_t{ slot.velocity } * std::uint32_t{ slot.duration };
                const auto elapsed_impulse = (now - slot.start_time) * std::uint32_t{ slot.velocity };
                return static_cast<float>(start_impulse) - static_cast<float>(elapsed_impulse);
            };

            const auto expected_it = std::ranges::min_element(slots_before, [&](const auto& lhs, const auto& rhs)
                                                              { return get_priority(lhs) < get_priority(rhs); });
            const auto expected_index = std::distance(slots_before.cbegin(), expected_it);

            const auto index = player_manager.insert_note(note, 50, true);

            THEN("it should still steal the lowest priority same note")
            {
                REQUIRE(index == expected_index);
                const auto& slots_after = player_manager.get_slots();
                REQUIRE(slots_after[index].velocity == 50);
            }
        }
    }
}

SCENARIO("Edge case: Multiple same notes with identical priorities")
{
    static constexpr auto note = std::uint8_t{ 36 };
    static constexpr auto velocity = std::uint8_t{ 100 };
    static constexpr auto duration = _10ms * 50;

    GIVEN("a player manager with identical same notes")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        const auto start_time = millis();

        // Add multiple identical same notes at the exact same time
        for (std::size_t i = 0; i < 5; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note, velocity), duration);
        }

        // Add different notes
        for (std::size_t i = 0; i < 5; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i + 1, velocity), duration);
        }

        delay(_10ms);

        WHEN("inserting another same note")
        {
            const auto index = player_manager.insert_note(note, 120, true);

            THEN("it should steal one of the same notes (any is valid)")
            {
                REQUIRE(index >= 0);
                REQUIRE(index < 5); // Should be one of the first 5 slots
            }
        }
    }
}

SCENARIO("Edge case: No same notes exist, steal globally lowest")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with no same notes")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        // Fill with different notes, varying priorities
        for (std::size_t i = 0; i < max_players; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i + 1, 100 - i * 5), _10ms * (20 + i * 5));
            delay(_10ms);
        }

        WHEN("inserting a note that doesn't exist yet")
        {
            const auto now = millis();
            const auto& slots_before = player_manager.get_slots();

            const auto get_priority = [now](const auto& slot) -> float
            {
                const auto start_impulse = std::uint32_t{ slot.velocity } * std::uint32_t{ slot.duration };
                const auto elapsed_impulse = (now - slot.start_time) * std::uint32_t{ slot.velocity };
                return static_cast<float>(start_impulse) - static_cast<float>(elapsed_impulse);
            };

            const auto expected_it = std::ranges::min_element(slots_before, [&](const auto& lhs, const auto& rhs)
                                                              { return get_priority(lhs) < get_priority(rhs); });
            const auto expected_index = std::distance(slots_before.cbegin(), expected_it);

            const auto index = player_manager.insert_note(note, 127, true);

            THEN("it should steal the globally lowest priority slot")
            {
                REQUIRE(index == expected_index);
                const auto& slots_after = player_manager.get_slots();
                REQUIRE(slots_after[index].note == note);
            }
        }
    }
}

SCENARIO("Edge case: Negative priority (elapsed > total impulse)")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with notes that have played beyond their expected duration")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        // Add a note with short duration
        auto idx = player_manager.insert_note(note, 100);
        player_manager.set_duration(idx, _10ms * 5);

        // Add more notes with longer durations
        for (std::size_t i = 1; i < max_players; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i, 80), _10ms * 100);
        }

        // Wait for first note to go way past its duration
        delay(_10ms * 20);

        WHEN("inserting a same note forcefully")
        {
            const auto now = millis();
            const auto& slots_before = player_manager.get_slots();

            const auto get_priority = [now](const auto& slot) -> float
            {
                const auto start_impulse = std::uint32_t{ slot.velocity } * std::uint32_t{ slot.duration };
                const auto elapsed_impulse = (now - slot.start_time) * std::uint32_t{ slot.velocity };
                return static_cast<float>(start_impulse) - static_cast<float>(elapsed_impulse);
            };

            // First slot should have deeply negative priority
            const auto first_priority = get_priority(slots_before[0]);
            REQUIRE(first_priority < 0);

            const auto index = player_manager.insert_note(note, 100, true);

            THEN("it should steal the slot with negative priority (lowest)")
            {
                REQUIRE(index == 0);
            }
        }
    }
}

SCENARIO("Edge case: All slots free except one")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with only one active slot")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        player_manager.set_duration(player_manager.insert_note(note, 100), _10ms * 100);

        WHEN("inserting the same note")
        {
            const auto index = player_manager.insert_note(note, 120);

            THEN("it should use a free slot, not steal the active one")
            {
                REQUIRE(index == 1); // Should use second slot
            }
        }
    }
}

SCENARIO("Edge case: Rapid retriggering of same note")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        WHEN("rapidly adding the same note multiple times")
        {
            std::array<int, max_players + 5> indices{};

            for (std::size_t i = 0; i < max_players + 5; ++i)
            {
                indices[i] = player_manager.insert_note(note, 100, true);
                player_manager.set_duration(indices[i], _10ms * 50);
                delay(1); // Very short delay
            }

            THEN("all insertions should succeed and eventually reuse slots")
            {
                for (const auto idx : indices)
                {
                    REQUIRE(idx >= 0);
                    REQUIRE(idx < static_cast<int>(max_players));
                }
            }

            AND_THEN("the last slots should have the same note")
            {
                const auto& slots = player_manager.get_slots();
                const auto same_note_count =
                std::count_if(slots.begin(), slots.end(), [](const auto& slot) { return slot.note == note; });

                REQUIRE(same_note_count == max_players); // All slots should be the same note
            }
        }
    }
}

SCENARIO("Edge case: Very high velocity vs very long duration")
{
    static constexpr auto note = std::uint8_t{ 36 };

    GIVEN("a player manager with contrasting priority factors")
    {
        auto player_manager = proc::PlayerManager<max_players>{ &millis };

        // Slot 0: Very high velocity, short duration (same note we'll retrigger)
        auto idx0 = player_manager.insert_note(note, 127);
        player_manager.set_duration(idx0, _10ms * 10);
        delay(_10ms);

        // Slot 1: Low velocity, very long duration (different note)
        auto idx1 = player_manager.insert_note(note + 1, 50);
        player_manager.set_duration(idx1, _10ms * 200);
        delay(_10ms);

        // Fill remaining slots with different notes
        for (std::size_t i = 2; i < max_players; ++i)
        {
            auto idx = player_manager.insert_note(note + 2 + i, 80);
            player_manager.set_duration(idx, _10ms * 100);
            delay(_10ms);
        }

        WHEN("inserting a same note as slot 0")
        {
            const auto now = millis();
            const auto& slots = player_manager.get_slots();

            const auto get_priority = [now](const auto& slot) -> float
            {
                const auto start_impulse = std::uint32_t{ slot.velocity } * std::uint32_t{ slot.duration };
                const auto elapsed_impulse = (now - slot.start_time) * std::uint32_t{ slot.velocity };
                return static_cast<float>(start_impulse) - static_cast<float>(elapsed_impulse);
            };

            // Calculate priorities
            const auto p0 = get_priority(slots[0]);
            const auto p1 = get_priority(slots[1]);

            CAPTURE(p0, p1);

            // Verify slot 0 has lower priority
            REQUIRE(p0 < p1);

            const auto index = player_manager.insert_note(note, 100, true);

            THEN("it should steal slot 0 (same note with lowest priority among same notes)")
            {
                REQUIRE(index == 0);
                const auto& slots_after = player_manager.get_slots();
                REQUIRE(slots_after[index].note == note);
                REQUIRE(slots_after[index].velocity == 100);
            }
        }
    }
}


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

SCENARIO("JSON serialization")
{
    const config::Params params{ .mode = config::Mode::Quiet, .beep_path = "/custom.wav", .beep_volume = 0.5F };

    std::string str;
    REQUIRE(reflect_json::serialize(params, str));

    config::Params p{};
    REQUIRE(reflect_json::deserialize(str, p));

    REQUIRE(p.mode == params.mode);
    REQUIRE(p.beep_path == params.beep_path);
    REQUIRE(p.beep_volume == params.beep_volume);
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

SCENARIO("Write config to a JSON file, then read it back")
{
    const std::string path = "test_config.json";
    fs::FileSystem filesystem{ "." };

    GIVEN("a Params struct serialized to JSON")
    {
        const config::Params params{ .mode = config::Mode::Quiet };

        std::string json;
        REQUIRE(reflect_json::serialize(params, json));

        std::vector<std::uint8_t> bytes(json.begin(), json.end());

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
        [[maybe_unused]] auto a = filesystem.write_file(path, { json.begin(), json.end() });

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

    [[maybe_unused]] auto a = filesystem.write_file(path, { '{', 'n', 'o', 't', ' ', 'j', 's', 'o', 'n' });

    const auto params = loadFromFile<config::Params>(filesystem, path);

    REQUIRE_FALSE(params.has_value());

    std::filesystem::remove(path);
}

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
