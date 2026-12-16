#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace wmp {

struct PackageImportResult {
    bool success = false;
    std::string preset_id;
    std::filesystem::path installed_path;
    std::vector<std::string> errors;
};

class PackageImporter {
public:
    PackageImportResult import_package(
        const std::filesystem::path& package,
        const std::filesystem::path& preset_store,
        std::uint64_t max_unpacked_bytes = 128ULL * 1024 * 1024);
};

} // namespace wmp

