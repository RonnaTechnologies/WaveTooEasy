#include "PlayersManager.hpp"
#include "support/test_support.hpp"
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <string>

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
            player_manager.set_duration(player_manager.insert_note(snare_note, velocity), t_1s);
            player_manager.set_duration(player_manager.insert_note(kick_note, velocity), t_1s);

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
                delay(t_10ms);
            }

            AND_WHEN("enough time is spent to free a slot")
            {
                delay(t_10ms);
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
                player_manager.set_duration(player_manager.insert_note(start_note + i, i + 1), t_1s);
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
                delay(t_10ms);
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
                delay(t_10ms);
            }

            delay(t_10ms);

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
                player_manager.set_duration(player_manager.insert_note(note, max_velocity - i * 10), t_10ms * 13);
                delay(t_10ms);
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
            player_manager.set_duration(player_manager.insert_note(note, 100), t_10ms * 5);
            delay(t_10ms);
        }

        // Add different notes that are still active
        for (std::size_t i = 0; i < 7; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i + 1, 80), t_10ms * 100);
            delay(t_10ms);
        }

        // Wait for same notes to expire
        delay(t_10ms * 10);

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
            player_manager.set_duration(player_manager.insert_note(note, 127, true), t_10ms * 100);
            delay(t_10ms);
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
    static constexpr auto duration = t_10ms * 50;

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

        delay(t_10ms);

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
            player_manager.set_duration(player_manager.insert_note(note + i + 1, 100 - i * 5), t_10ms * (20 + i * 5));
            delay(t_10ms);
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
        player_manager.set_duration(idx, t_10ms * 5);

        // Add more notes with longer durations
        for (std::size_t i = 1; i < max_players; ++i)
        {
            player_manager.set_duration(player_manager.insert_note(note + i, 80), t_10ms * 100);
        }

        // Wait for first note to go way past its duration
        delay(t_10ms * 20);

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

        player_manager.set_duration(player_manager.insert_note(note, 100), t_10ms * 100);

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
                player_manager.set_duration(indices[i], t_10ms * 50);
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
        player_manager.set_duration(idx0, t_10ms * 10);
        delay(t_10ms);

        // Slot 1: Low velocity, very long duration (different note)
        auto idx1 = player_manager.insert_note(note + 1, 50);
        player_manager.set_duration(idx1, t_10ms * 200);
        delay(t_10ms);

        // Fill remaining slots with different notes
        for (std::size_t i = 2; i < max_players; ++i)
        {
            auto idx = player_manager.insert_note(note + 2 + i, 80);
            player_manager.set_duration(idx, t_10ms * 100);
            delay(t_10ms);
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
