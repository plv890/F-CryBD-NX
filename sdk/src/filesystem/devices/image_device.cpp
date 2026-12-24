/**
 * @file        rex/filesystem/devices/image_device.cpp
 * @brief       Game data straight from an Xbox 360 disc image (see image_device.h)
 */

#include <rex/filesystem/devices/image_device.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <system_error>

#include <rex/filesystem.h>
#include <rex/filesystem/xbox_image.h>
#include <rex/logging.h>
#include <rex/string.h>

namespace rex::filesystem {

namespace {

namespace xi = xbox_image;

// The parts of a concatenation folder (or the one file) read as one storage. Each part is a PackStorage of its own (on the Switch an FsFile
// read at explicit offsets), so readers on several threads still need no lock here.
class JoinedStorage final : public PackStorage {
 public:
  bool Open(const std::vector<std::filesystem::path>& parts) {
    std::vector<uint64_t> sizes;
    for (const auto& part : parts) {
      std::error_code ec;
      const uint64_t size = std::filesystem::file_size(part, ec);
      auto storage = PackStorage::Open(part);
      if (ec || !storage) {
        REXFS_ERROR("[iso] cannot open {}", rex::path_to_utf8(part));
        return false;
      }
      sizes.push_back(size);
      size_ += size;
      parts_.push_back(std::move(storage));
    }
    read_ = xi::JoinParts(std::move(sizes), [this](size_t part, uint64_t offset, void* buffer, size_t size) {
      return parts_[part]->ReadAt(offset, buffer, size);
    });
    return true;
  }
  bool ReadAt(uint64_t offset, void* buffer, size_t size) override { return read_(offset, buffer, size); }
  uint64_t size() const { return size_; }
  const xi::ReadFn& reader() const { return read_; }

 private:
  std::vector<std::unique_ptr<PackStorage>> parts_;
  xi::ReadFn read_;
  uint64_t size_ = 0;
};

// The data of a game package inside the image (xbox_image.h ParseStfsVolume); keeps the image open.
class PackageStorage final : public PackStorage {
 public:
  PackageStorage(std::unique_ptr<PackStorage> image, xi::ReadFn data) : image_(std::move(image)), data_(std::move(data)) {}
  bool ReadAt(uint64_t offset, void* buffer, size_t size) override { return data_(offset, buffer, size); }

 private:
  std::unique_ptr<PackStorage> image_;  // data_ reads through it
  xi::ReadFn data_;
};

}  // namespace

ImageDevice::ImageDevice(const std::string_view mount_path, const std::filesystem::path& image)
    : PackDevice(mount_path, image), image_(image) {
  name_ = "GDFX";
}

bool ImageDevice::IsImage(const std::filesystem::path& path) {
  const auto parts = xi::FindParts(path);
  if (parts.empty()) return false;
  std::error_code ec;
  // A folder holding an extracted game (default.xex inside) is not a parts folder, whatever its name.
  if (std::filesystem::is_directory(path, ec) && std::filesystem::exists(path / "default.xex", ec)) return false;
  JoinedStorage storage;
  return storage.Open(parts) && (xi::HasGdfx(storage.reader(), storage.size()) ||
                                 xi::IsGamePackage(storage.reader(), storage.size()));
}

std::vector<std::filesystem::path> ImageDevice::FindImages(const std::filesystem::path& folder) {
  std::vector<std::filesystem::path> images;
  std::error_code ec;
  for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
    auto base = xi::ImageBaseName(entry.path());
    if (!base.empty() && std::find(images.begin(), images.end(), base) == images.end()) images.push_back(base);
  }
  std::sort(images.begin(), images.end());
  // Then the game packages, as the console keeps them: <title>/000D0000/<name>, that folder copied here as it is.
  std::vector<std::filesystem::path> packages;
  for (const auto& title : std::filesystem::directory_iterator(folder, ec)) {
    const std::string name = rex::path_to_utf8(title.path().filename());
    if (name.size() != 8 || name.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos) continue;
    std::error_code ec2;
    for (const auto& entry : std::filesystem::directory_iterator(title.path() / "000D0000", ec2)) {
      if (entry.is_regular_file(ec2) && IsImage(entry.path())) packages.push_back(entry.path());
    }
  }
  std::sort(packages.begin(), packages.end());
  images.insert(images.end(), packages.begin(), packages.end());
  return images;
}

bool ImageDevice::Initialize() {
  const auto start = std::chrono::steady_clock::now();
  const auto parts = xi::FindParts(image_);
  if (parts.empty()) {
    REXFS_ERROR("[iso] {}: no image file, or a part of its folder (00, 01, ...) is missing", rex::path_to_utf8(image_));
    return false;
  }
  auto storage = std::make_unique<JoinedStorage>();
  if (!storage->Open(parts)) return false;
  std::vector<xi::ImageFile> files;
  std::string error;
  if (xi::IsGamePackage(storage->reader(), storage->size())) {
    // The game package itself, not inside a disc: handled below like the one of an installer disc.
    files.push_back({"content/0000000000000000/00000000/000D0000/game", 0, storage->size()});
  } else if (!xi::ParseGdfx(storage->reader(), storage->size(), &files, &error)) {
    REXFS_ERROR("[iso] {}: {}", rex::path_to_utf8(image_), error);
    return false;
  }
  const uint64_t total = storage->size();
  if (const xi::ImageFile* package = xi::FindGamePackage(files)) {
    // The disc is an installer: the game is the package it installs, mounted here instead of the disc's own files.
    const xi::ReadFn image = storage->reader();
    const uint64_t at = package->offset, size = package->size;
    const std::string name = package->path;
    const xi::ReadFn read = [image, at, size](uint64_t offset, void* buffer, size_t bytes) {
      return offset <= size && bytes <= size - offset && image(at + offset, buffer, bytes);
    };
    xi::StfsInfo stfs;
    xi::ReadFn data;
    std::vector<xi::ImageFile> inner;
    if (!xi::ParseStfsVolume(read, size, &stfs, &inner, &data, &error)) {
      REXFS_ERROR("[iso] {}: {}: {}", rex::path_to_utf8(image_), name, error);
      return false;
    }
    REXFS_INFO("[iso] game package {}: title {:08X}, media {:08X}, {} files", name, stfs.title_id, stfs.media_id,
               inner.size());
    files = std::move(inner);
    storage_ = std::make_unique<PackageStorage>(std::move(storage), std::move(data));
  } else {
    storage_ = std::move(storage);
  }

  std::vector<TreeItem> items;
  items.reserve(files.size());
  for (auto& file : files) items.push_back({std::move(file.path), file.offset, file.size});
  rex::filesystem::FileInfo info{};
  rex::filesystem::GetInfo(parts.front(), &info);
  const size_t directories = BuildTree(items, info);
  REXFS_INFO("[iso] mounted '{}' ({} part{}, {:.1f} MB) at {}: {} files, {} directories in {:.1f} ms",
             rex::path_to_utf8(image_), parts.size(), parts.size() == 1 ? "" : "s",
             double(total) / (1024.0 * 1024.0), mount_path(), entry_count(), directories,
             std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
  if (!ResolvePath("default.xex")) {
    REXFS_ERROR("[iso] {} has no default.xex: not a game disc, or the wrong disc", rex::path_to_utf8(image_));
    return false;
  }
  return true;
}

}  // namespace rex::filesystem
