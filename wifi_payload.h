#pragma once
#include <string>
#include <string_view>
namespace wifi_qr {
inline std::string escape(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (char c : value) {
        if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') result += '\\';
        result += c;
    }
    return result;
}
// Inputs are UTF-8. "WPA" covers WPA/WPA2 personal and compatible transition networks.
inline std::string make(std::string_view ssid, std::string_view password,
                        std::string_view security, bool hidden) {
    std::string result = "WIFI:T:" + std::string(security) + ";S:" + escape(ssid) + ";";
    if (security != "nopass") result += "P:" + escape(password) + ";";
    if (hidden) result += "H:true;";
    return result + ";";
}
}
