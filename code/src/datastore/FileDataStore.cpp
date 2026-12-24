#include "FileDataStore.h"

#include "JsonSnapshot.h"

#include <windows.h>

#include <array>
#include <atomic>
#include <fstream>
#include <limits>
#include <new>
#include <string>
#include <system_error>
#include <utility>

namespace ledger {
namespace {

constexpr std::uintmax_t kMaximumSnapshotBytes =
    16u * 1024u * 1024u;
constexpr std::size_t kReadChunkSize = 64u * 1024u;

std::atomic<std::uint64_t> next_temporary_id{1};

std::uint64_t HashPath(const std::wstring& path) {
    constexpr std::uint64_t kOffsetBasis = 14695981039346656037ull;
    constexpr std::uint64_t kPrime = 1099511628211ull;
    std::uint64_t hash = kOffsetBasis;
    for (const wchar_t character : path) {
        hash ^= static_cast<std::uint64_t>(character);
        hash *= kPrime;
    }
    return hash;
}

class ScopedDestinationMutex {
public:
    explicit ScopedDestinationMutex(
        const std::filesystem::path& destination) {
        const std::wstring name =
            L"Local\\SharedLedgerSnapshot-" +
            std::to_wstring(HashPath(destination.wstring()));
        handle_ = CreateMutexW(nullptr, FALSE, name.c_str());
        if (handle_ == nullptr) {
            return;
        }
        const DWORD wait_result = WaitForSingleObject(handle_, 30000);
        if (wait_result == WAIT_OBJECT_0 ||
            wait_result == WAIT_ABANDONED) {
            acquired_ = true;
            return;
        }
        CloseHandle(handle_);
        handle_ = nullptr;
    }

    ~ScopedDestinationMutex() {
        if (acquired_) {
            ReleaseMutex(handle_);
        }
        if (handle_ != nullptr) {
            CloseHandle(handle_);
        }
    }

    ScopedDestinationMutex(const ScopedDestinationMutex&) = delete;
    ScopedDestinationMutex& operator=(const ScopedDestinationMutex&) = delete;

    bool acquired() const noexcept {
        return acquired_;
    }

private:
    HANDLE handle_{nullptr};
    bool acquired_{false};
};

class ScopedFileHandle {
public:
    explicit ScopedFileHandle(HANDLE handle) : handle_(handle) {}
    ~ScopedFileHandle() {
        if (handle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(handle_);
        }
    }

    ScopedFileHandle(const ScopedFileHandle&) = delete;
    ScopedFileHandle& operator=(const ScopedFileHandle&) = delete;

    HANDLE get() const noexcept {
        return handle_;
    }

    bool close() noexcept {
        if (handle_ == INVALID_HANDLE_VALUE) {
            return false;
        }
        const HANDLE handle = handle_;
        handle_ = INVALID_HANDLE_VALUE;
        return CloseHandle(handle) != 0;
    }

private:
    HANDLE handle_{INVALID_HANDLE_VALUE};
};

bool IsSafeRelativeSnapshotPath(const std::filesystem::path& path) {
    if (path.empty() || path.is_absolute() || path.has_root_name() ||
        path.has_root_directory() || !path.has_parent_path() || !path.has_filename()) {
        return false;
    }
    for (const auto& component : path) {
        if (component == "..") {
            return false;
        }
    }
    return true;
}

std::filesystem::path CaptureCurrentDirectory() {
    std::error_code error;
    auto root = std::filesystem::current_path(error);
    if (error) {
        return {};
    }
    return root.lexically_normal();
}

std::filesystem::path NormalizeRoot(std::filesystem::path root) {
    if (root.empty()) {
        return {};
    }
    std::error_code error;
    if (!root.is_absolute()) {
        root = std::filesystem::absolute(root, error);
        if (error) {
            return {};
        }
    }
    return root.lexically_normal();
}

std::filesystem::path ResolveSnapshotPath(
    const std::filesystem::path& root,
    const std::filesystem::path& requested) {
    if (root.empty() || requested.empty()) {
        return {};
    }
    if (!requested.is_absolute()) {
        if (!IsSafeRelativeSnapshotPath(requested)) {
            return {};
        }
        return (root / requested).lexically_normal();
    }

    const auto candidate = requested.lexically_normal();
    if (candidate.has_root_name() != root.has_root_name() ||
        candidate.has_root_directory() != root.has_root_directory()) {
        return {};
    }
    const auto relative = candidate.lexically_relative(root);
    if (relative.empty() || relative == "." || relative.is_absolute() ||
        relative.has_root_name() || relative.has_root_directory() ||
        !relative.has_parent_path() || !relative.has_filename()) {
        return {};
    }
    for (const auto& component : relative) {
        if (component == "..") {
            return {};
        }
    }
    return candidate;
}

Status PathError() {
    return Status{
        ErrorCode::InvalidArgument,
        "快照必须保存在项目子目录中，并使用相对路径。"};
}

bool WriteAll(HANDLE file, const std::string& data) {
    std::size_t offset = 0;
    while (offset < data.size()) {
        const std::size_t remaining = data.size() - offset;
        const DWORD requested = remaining >
                                        static_cast<std::size_t>((std::numeric_limits<DWORD>::max)())
                                    ? (std::numeric_limits<DWORD>::max)()
                                    : static_cast<DWORD>(remaining);
        DWORD written = 0;
        if (!WriteFile(
                file,
                data.data() + offset,
                requested,
                &written,
                nullptr) ||
            written == 0) {
            return false;
        }
        offset += written;
    }
    return true;
}

std::pair<HANDLE, std::filesystem::path> CreateTemporarySnapshotFile(
    const std::filesystem::path& parent) {
    constexpr int kMaximumAttempts = 128;
    for (int attempt = 0; attempt < kMaximumAttempts; ++attempt) {
        const auto sequence =
            next_temporary_id.fetch_add(1, std::memory_order_relaxed);
        const std::wstring name =
            L".ledger-" +
            std::to_wstring(GetCurrentProcessId()) + L"-" +
            std::to_wstring(GetCurrentThreadId()) + L"-" +
            std::to_wstring(sequence) + L".tmp";
        auto candidate = parent / name;
        const HANDLE handle = CreateFileW(
            candidate.c_str(),
            GENERIC_WRITE,
            0,
            nullptr,
            CREATE_NEW,
            FILE_ATTRIBUTE_TEMPORARY,
            nullptr);
        if (handle != INVALID_HANDLE_VALUE) {
            return {handle, std::move(candidate)};
        }
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) {
            break;
        }
    }
    return {INVALID_HANDLE_VALUE, {}};
}

} // namespace

FileDataStore::FileDataStore() : root_(CaptureCurrentDirectory()) {}

FileDataStore::FileDataStore(std::filesystem::path root)
    : root_(NormalizeRoot(std::move(root))) {}

Result<DatabaseSnapshot> FileDataStore::Load(
    const std::filesystem::path& source) {
    try {
        const auto resolved = ResolveSnapshotPath(root_, source);
        if (resolved.empty()) {
            return Result<DatabaseSnapshot>{PathError(), std::nullopt};
        }

        std::error_code error;
        const bool exists = std::filesystem::exists(resolved, error);
        if (error) {
            return Result<DatabaseSnapshot>{
                Status{ErrorCode::IoError, "无法检查快照路径。"},
                std::nullopt};
        }
        if (!exists) {
            return Result<DatabaseSnapshot>{
                Status{ErrorCode::NotFound, "快照文件不存在。"},
                std::nullopt};
        }

        const std::uintmax_t file_size =
            std::filesystem::file_size(resolved, error);
        if (error) {
            return Result<DatabaseSnapshot>{
                Status{ErrorCode::IoError, "无法读取快照文件大小。"},
                std::nullopt};
        }
        if (file_size > kMaximumSnapshotBytes) {
            return Result<DatabaseSnapshot>{
                Status{
                    ErrorCode::LimitExceeded,
                    "快照文件超过允许的最大大小。"},
                std::nullopt};
        }

        std::ifstream input{resolved, std::ios::binary};
        if (!input) {
            return Result<DatabaseSnapshot>{
                Status{ErrorCode::IoError, "无法打开快照文件。"},
                std::nullopt};
        }

        std::string json;
        json.reserve(static_cast<std::size_t>(file_size));
        std::array<char, kReadChunkSize> buffer{};
        while (input) {
            input.read(
                buffer.data(),
                static_cast<std::streamsize>(buffer.size()));
            const std::streamsize count = input.gcount();
            if (count <= 0) {
                break;
            }
            const auto chunk_size = static_cast<std::size_t>(count);
            if (json.size() > kMaximumSnapshotBytes - chunk_size) {
                return Result<DatabaseSnapshot>{
                    Status{
                        ErrorCode::LimitExceeded,
                        "快照文件超过允许的最大大小。"},
                    std::nullopt};
            }
            json.append(buffer.data(), chunk_size);
        }
        if (input.bad() || (input.fail() && !input.eof())) {
            return Result<DatabaseSnapshot>{
                Status{ErrorCode::IoError, "无法读取快照文件。"},
                std::nullopt};
        }
        return DeserializeSnapshot(json);
    } catch (const std::bad_alloc&) {
        return Result<DatabaseSnapshot>{
            Status{
                ErrorCode::LimitExceeded,
                "快照过大，无法分配内存。"},
            std::nullopt};
    } catch (const std::filesystem::filesystem_error&) {
        return Result<DatabaseSnapshot>{
            Status{ErrorCode::IoError, "无法访问快照文件。"},
            std::nullopt};
    } catch (const std::exception&) {
        return Result<DatabaseSnapshot>{
            Status{ErrorCode::InternalError, "读取快照时发生内部错误。"},
            std::nullopt};
    }
}

Status FileDataStore::Save(
    const std::filesystem::path& destination,
    const DatabaseSnapshot& snapshot) {
    const auto resolved = ResolveSnapshotPath(root_, destination);
    if (resolved.empty()) {
        return PathError();
    }

    auto serialized = SerializeSnapshot(snapshot);
    if (serialized.status.code != ErrorCode::Ok) {
        return serialized.status;
    }

    ScopedDestinationMutex destination_lock(resolved);
    if (!destination_lock.acquired()) {
        return Status{ErrorCode::IoError, "无法获取快照目标锁。"};
    }

    const auto parent = resolved.parent_path();
    std::error_code error;
    std::filesystem::create_directories(parent, error);
    if (error) {
        return Status{ErrorCode::IoError, "无法创建快照目录。"};
    }

    auto [handle, temporary] = CreateTemporarySnapshotFile(parent);
    if (handle == INVALID_HANDLE_VALUE) {
        return Status{ErrorCode::IoError, "无法创建唯一临时快照文件。"};
    }
    ScopedFileHandle file{handle};
    if (!WriteAll(file.get(), *serialized.value)) {
        file.close();
        std::filesystem::remove(temporary, error);
        return Status{ErrorCode::IoError, "无法写入临时快照文件。"};
    }
    if (!FlushFileBuffers(file.get())) {
        file.close();
        std::filesystem::remove(temporary, error);
        return Status{ErrorCode::IoError, "无法刷新临时快照文件。"};
    }
    if (!file.close()) {
        std::filesystem::remove(temporary, error);
        return Status{ErrorCode::IoError, "无法关闭临时快照文件。"};
    }

    if (MoveFileExW(
            temporary.c_str(),
            resolved.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) == 0) {
        std::filesystem::remove(temporary, error);
        return Status{ErrorCode::IoError, "无法以原子方式替换快照文件。"};
    }
    return Status{};
}

} // namespace ledger
