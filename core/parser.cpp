#include "parser.h"
#include "timestamp.h"

#include <arpa/inet.h>

#include <algorithm>
#include <charconv>
#include <cstring>

namespace {
bool IsSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r';
}

bool IsDigit(char ch) {
    return ch >= '0' && ch <= '9';
}

bool IsLetter(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool IsHostname(std::string_view host) {
    if (host.size() > 254) {
        return false;
    }
    if (host.back() == '.') {
        host.remove_suffix(1);
    }
    bool has_letter = false;
    while (!host.empty()) {
        const auto dot = host.find('.');
        const auto label = host.substr(0, dot);
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-') {
            return false;
        }
        for (char ch : label) {
            if (!IsLetter(ch) && !IsDigit(ch) && ch != '-') {
                return false;
            }
            has_letter = has_letter || IsLetter(ch);
        }
        if (dot == std::string_view::npos) {
            return has_letter;
        }
        host.remove_prefix(dot + 1);
    }
    return false;
}

bool IsClient(std::string_view client) {
    if (client.empty()) {
        return false;
    }
    if (client.size() < INET6_ADDRSTRLEN && client.find('\0') == std::string_view::npos) {
        char address[INET6_ADDRSTRLEN] = {};
        std::memcpy(address, client.data(), client.size());
        in_addr ipv4;
        in6_addr ipv6;
        if (inet_pton(AF_INET, address, &ipv4) == 1 || inet_pton(AF_INET6, address, &ipv6) == 1) {
            return true;
        }
    }
    return IsHostname(client);
}

class Fields {
public:
    explicit Fields(std::string_view text) : text_(text) {
        SkipSpace();
    }

    bool Empty() const { return text_.empty(); }

    bool StartsWith(char ch) const { return !Empty() && text_.front() == ch; }

    std::string_view Token() {
        const auto end = text_.find_first_of(" \t\r");
        const auto field = text_.substr(0, end);
        text_.remove_prefix(field.size());
        SkipSpace();
        return field;
    }

    std::optional<std::string_view> Delimited(char open, char close) {
        if (!StartsWith(open)) {
            return std::nullopt;
        }
        for (std::size_t end = 1; end < text_.size(); ++end) {
            if (open == '"' && text_[end] == '\\') {
                ++end;
            } else if (text_[end] == close) {
                if (end + 1 < text_.size() && !IsSpace(text_[end + 1])) {
                    return std::nullopt;
                }
                const auto field = text_.substr(1, end - 1);
                text_.remove_prefix(end + 1);
                SkipSpace();
                return field;
            }
        }
        return std::nullopt;
    }

private:
    void SkipSpace() {
        while (!Empty() && IsSpace(text_.front())) {
            text_.remove_prefix(1);
        }
    }

    std::string_view text_;
};

template <typename Number>
bool ParseNumber(std::string_view text, Number& value) {
    if (text.empty() || !IsDigit(text.front())) {
        return false;
    }
    const auto end = text.data() + text.size();
    const auto converted = std::from_chars(text.data(), end, value);
    return converted.ec == std::errc{} && converted.ptr == end;
}

bool IsHttpVersion(std::string_view protocol) {
    constexpr std::string_view prefix = "HTTP/";
    if (protocol.substr(0, prefix.size()) != prefix) {
        return false;
    }
    protocol.remove_prefix(prefix.size());
    const auto dot = protocol.find('.');
    const auto major = protocol.substr(0, dot);
    if (major.empty() || !std::all_of(major.begin(), major.end(), IsDigit)) {
        return false;
    }
    if (dot == std::string_view::npos) {
        return true;
    }
    const auto minor = protocol.substr(dot + 1);
    return !minor.empty() && std::all_of(minor.begin(), minor.end(), IsDigit);
}

bool ParseRequest(std::string_view request, LogInformation& data) {
    if (request == "-") {
        return true;
    }
    Fields fields(request);
    const auto method = fields.Token();
    const auto target = fields.Token();
    const auto protocol = fields.Token();
    constexpr std::string_view method_punctuation = "!#$%&'*+-.^`_|~";
    for (char ch : method) {
        if (!IsLetter(ch) && !IsDigit(ch) && method_punctuation.find(ch) == std::string_view::npos) {
            return false;
        }
    }
    if (method.empty() || target.empty() || !fields.Empty() ||
        (!protocol.empty() && !IsHttpVersion(protocol))) {
        return false;
    }

    data.operation = method;
    data.url = target;
    if (!protocol.empty()) {
        data.http_version = protocol.substr(5);
    }
    return true;
}

LogFormat ParseTail(Fields& fields) {
    int leading_quoted_fields = 0;
    while (leading_quoted_fields < 2 && fields.StartsWith('"')) {
        if (!fields.Delimited('"', '"')) {
            return LogFormat::Unknown;
        }
        ++leading_quoted_fields;
    }
    while (!fields.Empty()) {
        if (fields.StartsWith('"')) {
            if (!fields.Delimited('"', '"')) {
                return LogFormat::Unknown;
            }
        } else if (fields.StartsWith('[')) {
            if (!fields.Delimited('[', ']')) {
                return LogFormat::Unknown;
            }
        } else {
            fields.Token();
        }
    }
    return leading_quoted_fields == 2 ? LogFormat::Combined : LogFormat::Common;
}
}

LogInformation Parser::Parse(std::string_view line) const {
    Fields fields(line);
    const auto client = fields.Token();
    const auto identity = fields.Token();
    const auto user = fields.Token();
    const auto time = fields.Delimited('[', ']');
    const auto request = fields.Delimited('"', '"');
    const auto status = fields.Token();
    const auto size = fields.Token();

    LogInformation data;
    if (!IsClient(client) || identity.empty() || user.empty() || !time || !request ||
        status.size() != 3 || !ParseNumber(status, data.status) ||
        data.status < 100 || data.status > 599) {
        return {};
    }

    if (size != "-") {
        std::uint64_t bytes = 0;
        if (!ParseNumber(size, bytes)) {
            return {};
        }
        data.answer_size = bytes;
    }

    const auto timestamp = ParseLogTimestamp(*time);
    if (!timestamp || !ParseRequest(*request, data)) {
        return {};
    }
    data.format = ParseTail(fields);
    if (data.format == LogFormat::Unknown) {
        return {};
    }

    data.ip = client;
    data.time = *time;
    data.timestamp = *timestamp;
    data.parse_success = true;
    return data;
}
