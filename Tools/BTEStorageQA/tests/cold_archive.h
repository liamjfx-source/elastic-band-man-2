// Disposable journals only. No path arguments or save editor. The writer
// intentionally exits without running destructors at a selected checkpoint.
#pragma once
#include "Core/BTEWriter.h"
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string_view>

namespace cold {
namespace fs = std::filesystem;
using namespace bte;
using archive::Bytes;
using archive::Writer;

inline void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Trial {
    const fs::path root = "FreshJournal";
    const fs::path marker = root / "Owner";
    const fs::path scratch = root / "pending.part";
    const fs::path pages[2] = {root / "First.bte", root / "Next.bte"};
    Writer owner;
    archive::Journal book;
    std::string_view stop;

    explicit Trial(std::string_view point, bool write) : stop(point) {
        const auto dir = fs::current_path();
        check(dir.filename().string().starts_with("cold-") &&
              dir.parent_path().filename().string().starts_with("bte-crate-"), "wrong scratch location");
        if (write) {
            check(fs::is_empty(dir) && fs::create_directory(root), "refuse existing journal");
        } else {
            check(Writer::allowed(root.c_str(), true) && fs::is_regular_file(marker) &&
                  fs::file_size(marker) == 0, "no original lock marker");
        }
        check(owner.take(marker.c_str()) && owner.held(), "owner did not acquire journal");
        Writer rival;
        check(!rival.take(marker.c_str()), "second writer entered a locked journal");
    }

    void cut(std::string_view point) const {
        // A signal, assertion, timeout or unrelated failure is NOT a passing cut.
        if (stop == point) std::_Exit(73);
    }

    void save(const Snapshot& next, std::string_view step) {
        const auto data = archive::encode(next, book.sequence + 1);
        const auto& target = pages[book.next()];
        check(!data.empty() && owner.stage(scratch.c_str(), data), "could not flush scratch");
        if (step == "place") cut("place-staged");
        if (step == "move") cut("move-staged");
        check(owner.publish(scratch.c_str(), target.c_str(), data), "could not publish");
        if (step == "place") cut("place-published");
        Bytes disk;
        check(Writer::read(target.c_str(), disk) && book.commit(data, disk), "read-back failed");
        cut(step);
    }

    Snapshot recover(uint64_t expected) {
        Bytes a, b;
        Snapshot selected{};
        check(Writer::read(pages[0].c_str(), a) && Writer::read(pages[1].c_str(), b) &&
              book.read(a, b, selected), "unreadable journal");
        check(book.sequence == expected && book.slot == int((expected - 1) % 2) &&
              archive::encode(selected, expected) == (book.slot ? b : a), "wrong record after restart");
        return selected;
    }
};
}
