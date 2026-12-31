// Read exactly two hex-encoded detached buffers via stdin. No file operations.
#include "Core/BTEArchive.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace bte;
archive::Bytes readPage() {
    std::string line;
    line.reserve(8192);
    for (int c; (c = std::cin.get()) != '\n';) {
        if (c == std::char_traits<char>::eof() || line.size() == 8192)
            throw std::runtime_error("truncated or oversized page");
        line.push_back(static_cast<char>(c));
    }
    if (line.empty() || line.size() % 2)
        throw std::runtime_error("invalid input length");
    auto nibble = [](char c) -> uint8_t {
        if ('0' <= c && c <= '9') return uint8_t(c - '0');
        if ('a' <= c && c <= 'f') return uint8_t(c - 'a' + 10);
        throw std::runtime_error("invalid input encoding");
    };
    archive::Bytes bytes;
    for (size_t i = 0; i < line.size(); i += 2)
        bytes.push_back(uint8_t((nibble(line[i]) << 4) | nibble(line[i + 1])));
    return bytes;
}

uint64_t verifyPage(const archive::Bytes& page) {
    Snapshot decoded{};
    uint64_t number{};
    if (!archive::decode(page, decoded, number) || decoded.progress.room != Room::Island)
        throw std::runtime_error("chapter rejected an island record");
    if (archive::encode(decoded, number) != page)
        throw std::runtime_error("not a canonical v3 record");
    return number;
}
}

int main() {
    try {
        const auto first = readPage();
        const auto next = readPage();
        if (std::cin.peek() != std::char_traits<char>::eof()) throw std::runtime_error("extra input");
        const auto a = verifyPage(first);
        const auto b = verifyPage(next);
        if (std::max(a, b) - std::min(a, b) != 1) throw std::runtime_error("non-adjacent records");
        bte::archive::Journal journal;
        bte::Snapshot selected{};
        if (!journal.read(first, next, selected) || journal.sequence != std::max(a, b) ||
            journal.slot != (a > b ? 0 : 1) ||
            bte::archive::encode(selected, journal.sequence) != (a > b ? first : next))
            throw std::runtime_error("chapter journal selection mismatch");
        std::cout << "Both records round-trip. Journal selects generation " << journal.sequence << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "HOLD - " << error.what() << '\n';
        return 1;
    }
}
