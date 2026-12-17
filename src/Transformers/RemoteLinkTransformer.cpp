#include "Transformers/RemoteLinkTransformer.h"

namespace {

// A field may not carry the separator or a line end: '|' becomes '/',
// control characters are dropped.
std::string clean(const std::string& field) {
    std::string out;
    out.reserve(field.size());
    for (char c : field) {
        if (c == '|') out += '/';
        else if (static_cast<unsigned char>(c) >= 0x20) out += c;
    }
    return out;
}

// prefix + "|field" for each field that still fits in MAX_LINE.
std::string join(std::string line, const std::vector<std::string>& fields) {
    for (const auto& f : fields) {
        const std::string next = "|" + clean(f);
        if (line.size() + next.size() > RemoteLinkTransformer::MAX_LINE) break;
        line += next;
    }
    return line;
}

}  // namespace

std::string RemoteLinkTransformer::mode(const PinoutConfig& config) {
    return join("BP1|MODE|" + clean(config.getMode()), config.getMappings());
}

std::string RemoteLinkTransformer::conn(TerminalTypeEnum type, const std::string& info) {
    switch (type) {
        case TerminalTypeEnum::SerialPort: return "BP1|CONN|USB";
        case TerminalTypeEnum::WiFiAp:
        case TerminalTypeEnum::WiFiClient: return join("BP1|CONN|WIFI", {info});
        case TerminalTypeEnum::Standalone: return "BP1|CONN|STANDALONE";
        default: return "BP1|CONN|NONE";
    }
}

std::string RemoteLinkTransformer::adapter(const std::string& name, const std::string& description,
                                           const std::vector<std::string>& details) {
    std::vector<std::string> fields{name, description};
    fields.insert(fields.end(), details.begin(), details.end());
    return join("BP1|ADAPTER", fields);
}

std::string RemoteLinkTransformer::heartbeat() { return "BP1|HB"; }

RemoteRequest RemoteLinkTransformer::parse(const std::string& raw) {
    std::string line = raw;
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (line == "BP1|HIZ") return RemoteRequest::Hiz;
    if (line == "BP1|HELLO") return RemoteRequest::Hello;
    return RemoteRequest::None;
}
