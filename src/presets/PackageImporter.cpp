#include "presets/PackageImporter.hpp"

#include <archive.h>
#include <archive_entry.h>

#include <fstream>
#include <array>
#include <system_error>

namespace wmp {

namespace {

bool safe_relative_path(const char* raw) {
    if (!raw || raw[0] == '\0') return false;
    std::string path(raw);
    if (path.find('\\') != std::string::npos) return false;
    if (path.rfind('/', 0) == 0) return false;
    if (path.find("..") != std::string::npos) return false;
    return path == "manifest.toml" || path == "preset.toml"
        || path.rfind("passes/", 0) == 0
        || path.rfind("textures/", 0) == 0
        || path.rfind("thumbnails/", 0) == 0
        || path.rfind("licenses/", 0) == 0
        || path == "checksums.sha256"
        || path == "signature.ed25519";
}

std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::string manifest_preset_id(const std::string& manifest) {
    for (std::size_t pos = 0; pos < manifest.size();) {
        const std::size_t line_end = manifest.find('\n', pos);
        const std::string line = manifest.substr(pos, line_end == std::string::npos
            ? std::string::npos : line_end - pos);
        const std::size_t eq = line.find('=');
        if (eq != std::string::npos) {
            std::string key = line.substr(0, eq);
            while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
            if (key == "preset_id") {
                std::string value = line.substr(eq + 1);
                while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value.erase(value.begin());
                if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                    return value.substr(1, value.size() - 2);
                }
            }
        }
        if (line_end == std::string::npos) break;
        pos = line_end + 1;
    }
    return {};
}

} // namespace

PackageImportResult PackageImporter::import_package(
    const std::filesystem::path& package,
    const std::filesystem::path& preset_store,
    std::uint64_t max_unpacked_bytes) {
    PackageImportResult result;

    if (!std::filesystem::is_regular_file(package)) {
        result.errors.push_back("Package is not a regular file.");
        return result;
    }

    std::error_code ec;
    std::filesystem::create_directories(preset_store, ec);
    if (ec) {
        result.errors.push_back("Unable to create preset store: " + ec.message());
        return result;
    }

    const auto staging = preset_store / ".wmpkg-staging";
    std::filesystem::remove_all(staging, ec);
    ec.clear();
    std::filesystem::create_directories(staging, ec);
    if (ec) {
        result.errors.push_back("Unable to create staging directory: " + ec.message());
        return result;
    }

    archive* input = archive_read_new();
    archive_read_support_filter_all(input);
    archive_read_support_format_all(input);
    if (archive_read_open_filename(input, package.string().c_str(), 10240) != ARCHIVE_OK) {
        result.errors.push_back(std::string("Unable to open package: ") + archive_error_string(input));
        archive_read_free(input);
        std::filesystem::remove_all(staging, ec);
        return result;
    }

    std::uint64_t unpacked = 0;
    archive_entry* entry = nullptr;
    while (archive_read_next_header(input, &entry) == ARCHIVE_OK) {
        const char* raw = archive_entry_pathname(entry);
        if (!safe_relative_path(raw)) {
            result.errors.push_back(std::string("Unsafe package path: ") + (raw ? raw : "<null>"));
            archive_read_free(input);
            std::filesystem::remove_all(staging, ec);
            return result;
        }

        const la_int64_t entry_size = archive_entry_size(entry);
        if (entry_size < 0) {
            result.errors.push_back("Package contains an entry with no valid size.");
            archive_read_free(input);
            std::filesystem::remove_all(staging, ec);
            return result;
        }
        const std::uint64_t size = static_cast<std::uint64_t>(entry_size);
        if (unpacked + size > max_unpacked_bytes) {
            result.errors.push_back("Package exceeds the unpacked size limit.");
            archive_read_free(input);
            std::filesystem::remove_all(staging, ec);
            return result;
        }
        unpacked += size;

        if (archive_entry_filetype(entry) == AE_IFLNK
            || archive_entry_filetype(entry) == AE_IFSOCK
            || archive_entry_filetype(entry) == AE_IFCHR
            || archive_entry_filetype(entry) == AE_IFBLK) {
            result.errors.push_back(std::string("Unsupported package entry: ") + raw);
            archive_read_free(input);
            std::filesystem::remove_all(staging, ec);
            return result;
        }

        const std::filesystem::path destination = staging / raw;
        std::filesystem::create_directories(destination.parent_path(), ec);
        if (archive_entry_filetype(entry) == AE_IFDIR) {
            std::filesystem::create_directories(destination, ec);
            continue;
        }

        std::ofstream output(destination, std::ios::binary);
        if (!output) {
            result.errors.push_back("Unable to stage package file: " + destination.string());
            archive_read_free(input);
            std::filesystem::remove_all(staging, ec);
            return result;
        }
        std::array<char, 64 * 1024> buffer{};
        for (;;) {
            const long long received = archive_read_data(input, buffer.data(), buffer.size());
            if (received < 0) {
                result.errors.push_back(std::string("Archive read failure: ") + archive_error_string(input));
                archive_read_free(input);
                std::filesystem::remove_all(staging, ec);
                return result;
            }
            if (received == 0) break;
            output.write(buffer.data(), received);
        }
        output.close();
    }
    archive_read_free(input);

    const std::filesystem::path manifest = staging / "manifest.toml";
    const std::filesystem::path preset = staging / "preset.toml";
    if (!std::filesystem::is_regular_file(manifest)) {
        result.errors.push_back("Package is missing manifest.toml.");
        std::filesystem::remove_all(staging, ec);
        return result;
    }
    if (!std::filesystem::is_regular_file(preset)) {
        result.errors.push_back("Package is missing preset.toml.");
        std::filesystem::remove_all(staging, ec);
        return result;
    }

    result.preset_id = manifest_preset_id(read_text_file(manifest));
    if (result.preset_id.empty()) {
        result.errors.push_back("Package manifest must contain preset_id.");
        std::filesystem::remove_all(staging, ec);
        return result;
    }

    for (char ch : result.preset_id) {
        if (!(ch == '-' || ch == '_' || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'))) {
            result.errors.push_back("Preset ID contains unsupported characters.");
            std::filesystem::remove_all(staging, ec);
            return result;
        }
    }

    const std::filesystem::path destination = preset_store / result.preset_id;
    std::filesystem::remove_all(destination, ec);
    ec.clear();
    std::filesystem::rename(staging, destination, ec);
    if (ec) {
        result.errors.push_back("Unable to install preset: " + ec.message());
        std::filesystem::remove_all(staging, ec);
        return result;
    }

    result.success = true;
    result.installed_path = destination;
    return result;
}

} // namespace wmp

