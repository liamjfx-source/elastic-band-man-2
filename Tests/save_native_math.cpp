#include "EBMSaveRules.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>

#ifdef NDEBUG
#error These tests need assertions enabled.
#endif

namespace
{
using namespace EBMSaveRules;
constexpr std::int64_t Max = MaxSequence;
using Xp = EBMProgression::Xp;

void Fields()
{
    Xp Skills[EBMProgression::SkillCount]{};
    assert(ValidFields(1, 1, Skills, 6, 100, 0, 0, 0, 100));
    assert(ValidFields(2, Max, Skills, 6, 1, 0, 0, 0, 0));
    assert(!ValidFields(0, 1, Skills, 6, 100, 0, 0, 0, 100));
    assert(ValidFields(3, 1, Skills, 6, 100, 0, 0, 0, 100));
    assert(!ValidFields(4, 1, Skills, 6, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, 0, Skills, 6, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, -1, Skills, 6, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, 1, nullptr, 6, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, 1, Skills, 5, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, 1, Skills, 7, 100, 0, 0, 0, 100));
    assert(!ValidFields(2, 1, Skills, 6, 0, 0, 0, 0, 100));
    assert(!ValidFields(2, 1, Skills, 6, 100, -1, 0, 0, 100));
    assert(!ValidFields(2, 1, Skills, 6, 100, 0, -1, 0, 100));
    assert(!ValidFields(2, 1, Skills, 6, 100, 0, 0, -1, 100));
    for (float Bad : {-0.1f, 100.1f, (std::numeric_limits<float>::infinity)(),
                      (std::numeric_limits<float>::quiet_NaN)()})
        assert(!ValidFields(2, 1, Skills, 6, 100, 0, 0, 0, Bad));
    // Exercise runtime data in both signs, including quiet and signalling NaNs.
    for (std::uint32_t Bits : {0x7f800000u, 0xff800000u, 0x7f800001u, 0xff800001u,
                               0x7fc00000u, 0xffc00000u, 0xffffffffu})
    {
        float Invalid;
        std::memcpy(&Invalid, &Bits, sizeof(Invalid));
        assert(!FiniteFloat(Invalid));
        assert(!ValidFields(2, 1, Skills, 6, 100, 0, 0, 0, Invalid));
        assert(!ValidPreferences(false, 0, 0, Invalid));
    }
    for (auto& Skill : Skills)
    {
        Skill = -1;
        assert(!ValidFields(2, 1, Skills, 6, 100, 0, 0, 0, 100));
        Skill = EBMProgression::MaxXp + 1;
        assert(!ValidFields(2, 1, Skills, 6, 100, 0, 0, 0, 100));
        Skill = EBMProgression::MaxXp;
        assert(ValidFields(2, 1, Skills, 6, 100, 0, 0, 0, 100));
    }
    for (int Level = 1; Level <= 1000; ++Level)
    {
        Skills[1] = EBMProgression::RequiredXp(Level);
        const int MaxHealth = EBMProgression::MaxBands(Level);
        for (int Schema : {1, 2, 3})
        {
            assert(ValidFields(Schema, 1, Skills, 6, MaxHealth, 0, 99, 2, 50));
            assert(!ValidFields(Schema, 1, Skills, 6, MaxHealth + 1, 0, 99, 2, 50));
        }
    }
}

void Backpack()
{
    static_assert(KnownItem("Logs", 4));
    static_assert(KnownItem(u"Timber", 6));
    static_assert(KnownItem(L"Stone", 5));
    static_assert(KnownItem("Scrap metal", 11));
    static_assert(KnownItem(L"Basic axe", 9));
    static_assert(KnownItem(u"Healing bundle", 14));
    static_assert(!KnownItem("logs", 4));
    static_assert(!KnownItem("Basic axe ", 10));
    static_assert(!KnownItem("Lo\0s", 4));
    static_assert(!KnownItem("New unknown item", 16));
    static_assert(!KnownItem("", 0));
    static_assert(!KnownItem<char>(nullptr, 4));

    assert(!ValidPreferences(true, 0, 0, 480));
    assert(!ValidPreferences(false, -1, 0, 480));
    assert(ValidPreferences(false, 0, 0, 145));
    assert(ValidPreferences(true, (std::numeric_limits<int>::max)(), TutorialMask, 2400));
    assert(!ValidPreferences(true, 1, 0, 144.99f));
    assert(!ValidPreferences(true, 1, 0, 2400.01f));
    assert(ValidPreferences(true, 1, 0, 220, PreviousVersion));
    assert(ValidPreferences(true, 1, 0, 1800, PreviousVersion));
    assert(!ValidPreferences(true, 1, 0, 145, PreviousVersion));
    assert(!ValidPreferences(true, 1, 0, 2400, PreviousVersion));
    assert(!ValidPreferences(false, 0, 0, 480, LegacyVersion));
    assert(!ValidPreferences(false, 0, 0, 480, 4));
    assert(!ValidPreferences(true, 1, 0, (std::numeric_limits<float>::quiet_NaN)()));
    for (int Bit = 0; Bit < 32; ++Bit)
        assert(ValidPreferences(true, 1, std::uint32_t(1) << Bit, 480) == (Bit < 24));
}

constexpr Slot Present(std::int64_t Value) { return {Status::Valid, Value}; }

void Rotation()
{
    for (int A = 0; A < 100; ++A)
    {
        for (int B = 0; B < 100; ++B)
        {
            const auto Decision = Select(A ? Present(A) : Slot{}, B ? Present(B) : Slot{}, true);
            assert(Decision.LoadIndex == (A == 0 && B == 0 ? -1 : A >= B ? 0 : 1));
            assert(Decision.WriteIndex == (A == 0 && B == 0 ? 0 : A >= B ? 1 : 0));
            assert(Decision.NextSequence == (A > B ? A : B) + 1);
            assert(Decision.Problem == Issue::None);
        }
    }
    const auto Duplicate = Select(Present(1), Present(1), false);
    assert(Duplicate.LoadIndex < 0 && Duplicate.WriteIndex < 0 && Duplicate.Problem == Issue::Conflict);
    const auto Exhausted = Select(Present(Max - 1), Present(Max), false);
    assert(Exhausted.LoadIndex == 1 && Exhausted.WriteIndex < 0 && Exhausted.Problem == Issue::Exhausted);
    assert(Select(Present(Max - 1), {}, false).NextSequence == Max);
    for (Slot Sibling : {Slot{}, Present(10), Present(Max), Slot{Status::Damaged, 0}})
    {
        for (bool Reverse : {false, true})
        {
            const auto Pick = [&](Slot Other) {
                return Reverse ? Select(Sibling, Other, false) : Select(Other, Sibling, false);
            };
            const auto NewFormat = Pick({Status::Unsupported, 400});
            assert(NewFormat.LoadIndex < 0 && NewFormat.WriteIndex < 0 &&
                   NewFormat.Problem == Issue::Unsupported);
            for (Slot Bad : {Slot{Status::Damaged, 400}, Slot{Status::Unreadable, 400},
                             Present(0), Present(-100)})
            {
                const auto Decision = Pick(Bad);
                assert(Decision.Problem == Issue::Recovery);
                assert(Decision.LoadIndex == (Sibling.State == Status::Valid ? Reverse ? 0 : 1 : -1));
                assert(Decision.WriteIndex < 0 && Decision.NextSequence == 0);
            }
        }
    }
}

// The production adapter supplies FCrc::MemCrc32. This portable stand-in checks
// payload bounds and verifies the header requires a matching checksum.
std::uint32_t Fingerprint(const std::uint8_t* Bytes, int Size)
{
    assert(Size == 11);
    std::uint32_t Sum = 0;
    for (int Index = 0; Index < Size; ++Index) Sum += Bytes[Index];
    return Sum;
}

void Envelope()
{
    std::array<std::uint8_t, HeaderSize + 11> Buffer{};
    for (int Index = 0; Index < 11; ++Index)
        Buffer[HeaderSize + Index] = static_cast<std::uint8_t>(Index * 15);
    const auto Length = static_cast<int>(Buffer.size());
    WriteHeader(Buffer.data(), 11, Fingerprint(Buffer.data() + HeaderSize, 11));
    assert(Inspect(Buffer.data(), Length, Fingerprint) == Status::Valid);
    assert(Inspect(nullptr, Length, Fingerprint) == Status::Damaged);
    for (int Size = 0; Size < Length; ++Size)
        assert(Inspect(Buffer.data(), Size, Fingerprint) == Status::Damaged);
    for (int Offset = 0; Offset < Length; ++Offset)
    {
        for (int Bit = 0; Bit < 8; ++Bit)
        {
            auto Corrupt = Buffer;
            Corrupt[Offset] ^= static_cast<std::uint8_t>(1u << Bit);
            const auto Result = Inspect(Corrupt.data(), Length, Fingerprint);
            // A 3->2 envelope is structurally valid; UE Decode checks payload schema equality.
            const auto Expected = Offset == 4 && Bit == 0 ? Status::Valid :
                (Offset >= 4 && Offset < 8 ? Status::Unsupported : Status::Damaged);
            assert(Result == Expected);
        }
    }
    Put32(Buffer.data() + 8, UINT32_MAX);
    assert(Get32(Buffer.data() + 8) == UINT32_MAX);
    assert(Inspect(Buffer.data(), Length, Fingerprint) == Status::Damaged);
}
}

int main()
{
    Fields();
    Backpack();
    Rotation();
    Envelope();
    std::cout << "Save PASS: 1000 capacity levels (v1/v2/v3), 10000 slot pairs, 216 single-bit errors, "
                 "truncation, unsupported data, conflict, recovery, inventory and preferences\n";
}
