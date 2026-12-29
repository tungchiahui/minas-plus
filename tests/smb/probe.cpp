#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <stop_token>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <winsock2.h>
#endif

#include <smb2/smb2.h>

#include <smb2/libsmb2.h>

namespace
{

constexpr auto kFileName = "样本.bin";
constexpr std::size_t kSize = 131089;
constexpr std::size_t kChunkSize = 16384;

auto report(std::string_view result, std::size_t bytes = 0) -> int
{
    std::cout << result << ' ' << bytes << '\n';
    return result == "complete" ? EXIT_SUCCESS : EXIT_FAILURE;
}

struct ReadResult {
    std::string_view status;
    std::size_t bytes;
    bool can_close = true;
};

auto read_sample(smb2_context* context, smb2fh* file, const std::stop_token& token,
                 const auto& on_progress) -> ReadResult
{
    std::array<std::uint8_t, kChunkSize> buffer{};
    const auto chunk = std::min<std::uint32_t>(kChunkSize, smb2_get_max_read_size(context));
    std::size_t offset = 0;
    while (offset < kSize) {
        if (token.stop_requested()) {
            return {"cancelled", offset};
        }
        const auto count = smb2_pread(context, file, buffer.data(), chunk, offset);
        if (count == -EACCES) {
            return {"denied", offset};
        }
        if (count == -ETIMEDOUT) {
            return {"timeout", offset, false};
        }
        if (count < 0) {
            return {"read_error", offset, false};
        }
        if (count == 0 || static_cast<std::size_t>(count) > kSize - offset) {
            return {"size_changed", offset};
        }
        for (int i = 0; i < count; ++i) {
            if (buffer[i] != (offset + i) % 251) {
                return {"mismatch", offset};
            }
        }
        offset += count;
        on_progress();
    }
    return {"complete", offset};
}

auto probe(int port, bool cancel_after_chunk) -> int
{
    const std::unique_ptr<smb2_context, decltype(&smb2_destroy_context)> context(
        smb2_init_context(), smb2_destroy_context);
    auto* smb = context.get();
    if (!smb) {
        return report("init_failed");
    }

    // 只接受本机测试端口，显式指定临时访客身份，不继承系统登录信息。
    const auto url = "smb://127.0.0.1:" + std::to_string(port) + "/fixture/?sec=ntlmssp";
    const std::unique_ptr<smb2_url, decltype(&smb2_destroy_url)> endpoint(
        smb2_parse_url(smb, url.c_str()), smb2_destroy_url);
    smb2_set_timeout(smb, 2);
    smb2_set_user(smb, "guest");
    smb2_set_domain(smb, "");
    smb2_set_workstation(smb, "fixture");
    smb2_set_password(smb, "");
    if (!endpoint || smb2_connect_share(smb, endpoint->server, endpoint->share, "guest") != 0) {
        return report("connect_failed");
    }
    if (smb2_get_dialect(smb) != SMB2_VERSION_0202) {
        return report("unexpected_dialect");
    }
    auto* directory = smb2_opendir(smb, "");
    if (!directory) {
        return report("scan_failed");
    }
    std::size_t entries = 0;
    bool found = false;
    while (auto* entry = smb2_readdir(smb, directory)) {
        const std::string_view name(entry->name);
        if (name == "." || name == "..") {
            continue;
        }
        ++entries;
        found = name == kFileName && entry->st.smb2_type == SMB2_TYPE_FILE &&
                entry->st.smb2_size == kSize;
    }
    smb2_closedir(smb, directory);
    if (entries == 0) {
        return report("empty_unverified");
    }
    if (entries != 1 || !found) {
        return report("unexpected_listing");
    }

    auto* file = smb2_open(smb, kFileName, O_RDONLY);
    if (!file) {
        return report("open_failed");
    }
    std::stop_source cancellation;
    const auto result = read_sample(smb, file, cancellation.get_token(), [&] {
        if (cancel_after_chunk) {
            cancellation.request_stop();
        }
    });
    // 关闭请求完成后句柄可能已释放，即使返回错误也不能重试。
    if (result.can_close) {
        const auto close_result = smb2_close(smb, file);
        if (close_result != 0 && result.status == "complete") {
            return report("close_failed", result.bytes);
        }
    }
    return report(result.status, result.bytes);
}

} // namespace

auto main(int argc, char* argv[]) -> int
{
    if (argc != 2 && (argc != 3 || std::string_view(argv[2]) != "--cancel")) {
        return EXIT_FAILURE;
    }
    const std::string_view input(argv[1]);
    int port = 0;
    const auto [end, error] = std::from_chars(input.data(), input.data() + input.size(), port);
    if (error != std::errc{} || end != input.data() + input.size() || port < 1024 || port > 65535) {
        return EXIT_FAILURE;
    }
#ifdef _WIN32
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        return report("winsock_failed");
    }
    const auto result = probe(port, argc == 3);
    WSACleanup();
    return result;
#else
    return probe(port, argc == 3);
#endif
}
