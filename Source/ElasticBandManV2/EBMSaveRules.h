#pragma once

#include "EBMProgression.h"
#include "EBMSkiEquipment.h"
#include <cstring>
#include <cstdint>
#include <limits>
#include <string_view>

// Pure rules shared by the UE save service and the portable tests.
namespace EBMSaveRules
{
inline constexpr int LegacyVersion = 1;
inline constexpr int PreviousVersion = 2;
inline constexpr int Version = 3;
inline constexpr float CurrentMinZoom = 145.f;
inline constexpr float CurrentMaxZoom = 2400.f;
constexpr bool FramedVersion(std::uint32_t Schema) { return Schema == PreviousVersion || Schema == Version; }
inline constexpr std::int64_t MaxSequence = (std::numeric_limits<std::int64_t>::max)();
inline constexpr std::uint32_t TutorialMask = 0x00ffffffu;

// Optimised game builds may assume finite floats and discard std::isfinite.
// Inspect the IEEE-754 exponent before any arithmetic on a stored value.
inline bool FiniteFloat(float Value)
{
    static_assert(sizeof(float) == sizeof(std::uint32_t) && std::numeric_limits<float>::is_iec559);
    std::uint32_t Bits;
    std::memcpy(&Bits, &Value, sizeof(Bits));
    return (Bits & 0x7f800000u) != 0x7f800000u;
}

inline bool ValidFields(int Schema, std::int64_t Sequence, const EBMProgression::Xp* XP,
                        int SkillCount, int Bands, int Money, int Loot, int Bundles, float Energy)
{
    if ((Schema != Version && Schema != PreviousVersion && Schema != LegacyVersion) || Sequence <= 0 || !XP ||
        SkillCount != EBMProgression::SkillCount || Money < 0 || Loot < 0 || Bundles < 0 ||
        !FiniteFloat(Energy) || Energy < 0 || Energy > 100)
        return false;
    for (int Index = 0; Index < SkillCount; ++Index)
        if (XP[Index] < 0 || XP[Index] > EBMProgression::MaxXp) return false;
    return Bands > 0 && Bands <= EBMProgression::MaxBands(EBMProgression::LevelForXp(XP[1]));
}

inline bool ValidPreferences(bool Equipped, int Axes, std::uint32_t Milestones, float Zoom,
                             int Schema = Version)
{
    if (Schema != Version && Schema != PreviousVersion) return false;
    const float Min = Schema == PreviousVersion ? 220.f : CurrentMinZoom;
    const float Max = Schema == PreviousVersion ? 1800.f : CurrentMaxZoom;
    return Axes >= 0 && (!Equipped || Axes > 0) && (Milestones & ~TutorialMask) == 0 &&
        FiniteFloat(Zoom) && Zoom >= Min && Zoom <= Max;
}

// Match the entire, exact ID. Do not silently round-trip or drop unrecognised
// entries from a newer inventory. This constrains item types, never quantities.
template<typename Character>
constexpr bool KnownItem(const Character* Key, int Length)
{
    if (!Key || Length <= 0) return false;
    constexpr std::string_view Items[] = {
        "Logs", "Timber", "Stone", "Scrap metal", "Basic axe", "Healing bundle",
        "Rental ski kit", "Owned ski kit"
    };
    for (const std::string_view Item : Items)
    {
        if (static_cast<int>(Item.size()) != Length) continue;
        int Index = 0;
        while (Index < Length && Key[Index] == Item[Index]) ++Index;
        if (Index == Length) return true;
    }
    return false;
}

enum class Status { Missing, Valid, Damaged, Unreadable, Unsupported };
struct Slot
{
    Status State = Status::Missing;
    std::int64_t Sequence = 0;
};

enum class Issue { None, Recovery, Unsupported, Conflict, Exhausted };
struct Selection
{
    int LoadIndex = -1;
    int WriteIndex = -1;
    std::int64_t NextSequence = 0;
    Issue Problem = Issue::None;
};

// A bad sibling may be the newest copy or only temporarily unavailable.
// Permit an explicit restore from the good copy, never overwrite the bad one.
constexpr Selection Select(Slot A, Slot B, bool SameData)
{
    if (A.State == Status::Unsupported || B.State == Status::Unsupported)
        return {-1, -1, 0, Issue::Unsupported};
    const auto First = A.State == Status::Valid && A.Sequence > 0 ? A.Sequence : 0;
    const auto Second = B.State == Status::Valid && B.Sequence > 0 ? B.Sequence : 0;
    if (First > 0 && First == Second && !SameData)
        return {-1, -1, 0, Issue::Conflict};
    const int Load = First == 0 && Second == 0 ? -1 : First >= Second ? 0 : 1;
    if ((!First && A.State != Status::Missing) || (!Second && B.State != Status::Missing))
        return {Load, -1, 0, Issue::Recovery};
    const auto Latest = First > Second ? First : Second;
    if (Latest == MaxSequence) return {Load, -1, 0, Issue::Exhausted};
    return {Load, Load == 0 ? 1 : 0, Latest + 1, Issue::None};
}

// UE serializes the snapshot itself. A small little-endian envelope lets us
// reject truncation or accidental data changes before decoding the UE archive.
inline constexpr int HeaderSize = 16;
constexpr void Put32(std::uint8_t* Dest, std::uint32_t Value)
{
    for (int Byte = 0; Byte < 4; ++Byte)
        Dest[Byte] = static_cast<std::uint8_t>(Value >> (8 * Byte));
}

constexpr std::uint32_t Get32(const std::uint8_t* Src)
{
    std::uint32_t Value = 0;
    for (int Byte = 0; Byte < 4; ++Byte)
        Value |= static_cast<std::uint32_t>(Src[Byte]) << (8 * Byte);
    return Value;
}

constexpr void WriteHeader(std::uint8_t* Bytes, std::uint32_t PayloadSize, std::uint32_t Checksum)
{
    Bytes[0] = 'E'; Bytes[1] = 'B'; Bytes[2] = 'M'; Bytes[3] = 'S';
    Put32(Bytes + 4, Version);
    Put32(Bytes + 8, PayloadSize);
    Put32(Bytes + 12, Checksum);
}

template<typename ChecksumFunction>
Status Inspect(const std::uint8_t* Bytes, int Length, ChecksumFunction Checksum)
{
    if (!Bytes || Length <= HeaderSize) return Status::Damaged;
    if (Bytes[0] != 'E' || Bytes[1] != 'B' || Bytes[2] != 'M' || Bytes[3] != 'S')
        return Status::Damaged;
    if (!FramedVersion(Get32(Bytes + 4))) return Status::Unsupported;
    const int PayloadSize = Length - HeaderSize;
    if (Get32(Bytes + 8) != static_cast<std::uint32_t>(PayloadSize) ||
        Get32(Bytes + 12) != Checksum(Bytes + HeaderSize, PayloadSize))
        return Status::Damaged;
    return Status::Valid;
}
}
