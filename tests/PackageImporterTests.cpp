#include "presets/PackageImporter.hpp"

#include <cassert>
#include <filesystem>

int package_importer_tests() {
    wmp::PackageImporter importer;
    const std::filesystem::path store = std::filesystem::temp_directory_path()
        / "wired-media-prism-tests";
    std::filesystem::remove_all(store);
    const auto missing = importer.import_package(
        std::filesystem::temp_directory_path() / "missing.wmpkg",
        store);
    assert(!missing.success);
    assert(!missing.errors.empty());

    const auto small = importer.import_package(
        std::filesystem::temp_directory_path() / "missing-package.wmpkg",
        store,
        1024);
    assert(!small.success);
    return 0;
}

