#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace mc_java {
using List = std::vector<std::string>;
using Map = std::map<std::string, long long>;
using Peers = std::map<std::string, std::string>;
inline std::string get(Peers const& m, std::string const& k, std::string fallback = {}) {
    auto it = m.find(k);
    return it == m.end() ? fallback : it->second;
}
inline std::string put(Peers& m, std::string const& k, std::string const& value) {
    auto old = get(m, k);
    m[k] = value;
    return old;
}
inline bool truth(bool value) { return value; }
inline std::string styled(std::string const& text, [[maybe_unused]] List const& styles) {
#ifdef COMPAT_LL_SDK
    return text; // The trace projects visible text.
#else
    std::string prefix;
    for (auto const& style : styles) prefix += style;
    return prefix + text + "\302\247r";
#endif
}
inline std::string join(std::string const& sep, List const& values) {
    std::string out;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out += sep;
        out += values[i];
    }
    return out;
}
inline std::string str(bool b) { return b ? "true" : "false"; }
inline std::string str(long long n) { return std::to_string(n); }
template<typename T> inline std::string str(T n) {
    char buf[64];
    auto end = std::to_chars(buf, buf + sizeof(buf), n).ptr;
    std::string text(buf, end);
    if (std::isfinite(n) && text.find_first_of(".eE") == std::string::npos) text += ".0";
    return text;
}
inline std::string str(List const& v) { return "[" + join(", ", v) + "]"; }
inline std::string str(Map const& v) {
    List parts;
    for (auto const& [k, n] : v) parts.push_back(k + "=" + str(n));
    return "{" + join(", ", parts) + "}";
}
template<class T> inline T number(std::string const& s) {
    T value{};
    std::from_chars(s.data(), s.data() + s.size(), value);
    return value;
}
inline std::string changeCase(std::string s, bool upper) {
    for (char& c : s) {
        auto u = static_cast<unsigned char>(c);
        c = static_cast<char>(upper ? std::toupper(u) : std::tolower(u));
    }
    return s;
}
inline std::string trim(std::string const& s) {
    auto i = s.find_first_not_of(" \t\r\n\f\v");
    return i == std::string::npos ? "" : s.substr(i, s.find_last_not_of(" \t\r\n\f\v") - i + 1);
}
inline std::string substring(std::string const& s, long long first, long long end = -1) {
    if (first < 0 || static_cast<std::size_t>(first) > s.size()) return {};
    return s.substr(first, end < 0 ? std::string::npos : (std::max)(0LL, end - first));
}
inline std::string replace(std::string s, std::string const& part, std::string const& sub) {
    if (part.empty()) return s;
    for (std::size_t i = 0; (i = s.find(part, i)) != std::string::npos; i += sub.size())
        s.replace(i, part.size(), sub);
    return s;
}
// A bounded subset of Java Formatter. Never use a Java string as a printf format.
inline std::string format(std::string const& fmt, List const& values) {
    std::string out;
    std::size_t next = 0;
    for (std::size_t i = 0; i < fmt.size(); ++i) {
        if (fmt[i] != '%' || i + 1 >= fmt.size()) { out += fmt[i]; continue; }
        if (fmt[i + 1] == '%') { out += '%'; ++i; continue; }
        if (fmt[i + 1] == 'n') { out += '\n'; ++i; continue; }
        auto j = i + 1;
        auto digits = [&]() {
            std::size_t n = 0;
            while (j < fmt.size() && fmt[j] >= '0' && fmt[j] <= '9')
                n = (std::min)(n * 10 + (fmt[j++] - '0'), std::size_t{4096});
            return n;
        };
        auto width = digits();
        bool indexed = j < fmt.size() && fmt[j] == '$' && width != 0;
        auto k = indexed ? width - 1 : next;
        if (indexed) { ++j; width = digits(); }
        auto precision = std::size_t{6};
        if (j < fmt.size() && fmt[j] == '.') { ++j; precision = digits(); }
        if (j >= fmt.size() || k >= values.size() ||
            std::string("sSdbf").find(fmt[j]) == std::string::npos) { out += '%'; continue; }
        if (!indexed) ++next;
        auto val = values[k];
        if (fmt[j] == 'S') val = changeCase(val, true);
        if (fmt[j] == 'f') {
            std::ostringstream stream;
            stream << std::fixed << std::setprecision(static_cast<int>(precision)) << number<double>(val);
            val = stream.str();
        }
        if (width > val.size()) out.append(width - val.size(), fmt[i + 1] == '0' ? '0' : ' ');
        out += val;
        i = j;
    }
    return out;
}
inline bool contains(List const& values, std::string const& s) {
    return std::find(values.begin(), values.end(), s) != values.end();
}
inline bool add(List& values, std::string const& s) { values.push_back(s); return true; }
inline bool insert(List& values, std::string const& s) {
    return !contains(values, s) && add(values, s);
}
inline bool remove(List& values, std::string const& s) {
    auto i = std::find(values.begin(), values.end(), s);
    if (i == values.end()) return false;
    values.erase(i);
    return true;
}
inline long long get(Map const& m, std::string const& k, long long fallback = 0) {
    auto it = m.find(k);
    return it == m.end() ? fallback : it->second;
}
inline long long put(Map& m, std::string const& k, long long n) {
    auto old = get(m, k);
    m[k] = n;
    return old;
}
inline long long divide(long long n, long long d, bool remainder) {
    if (!d) return 0;
    if (d == -1 && n == (std::numeric_limits<long long>::min)()) return remainder ? 0 : n;
    return remainder ? n % d : n / d;
}
inline long long absolute(long long n) {
    return n < 0 && n != (std::numeric_limits<long long>::min)() ? -n : n;
}
inline long long narrow(double n) {
    if (std::isnan(n)) return 0;
    constexpr auto lo = (std::numeric_limits<long long>::min)();
    constexpr auto hi = (std::numeric_limits<long long>::max)();
    if (n <= static_cast<double>(lo)) return lo;
    if (n >= static_cast<double>(hi)) return hi;
    return static_cast<long long>(n);
}
} // namespace mc_java

#include <memory>
#include <type_traits>

namespace mc_nbt {
template<class T> using Row = std::map<std::string, T>;
template<class T> using Column = std::map<std::string, Row<T>>;
struct Storage {
    Column<std::string> strings;
    Column<long long> integers;
    Column<bool> flags;
};
class Tag {
    std::shared_ptr<Storage> temporary;
    Column<std::string>* strings;
    Column<long long>* integers;
    Column<bool>* flags;
    std::string owner, path;

    template<class T> Column<T>& column() const {
        if constexpr (std::is_same_v<T, std::string>) return *strings;
        else if constexpr (std::is_same_v<T, long long>) return *integers;
        else return *flags;
    }
    // Escape separators in user-defined keys. A trailing slash denotes a
    // compound, including an empty compound with no scalar fields.
    std::string slot(std::string const& key) const {
        std::string out = path;
        out += '.';
        for (char c : key) {
            if (c == '~') out += "~0";
            else if (c == '/') out += "~1";
            else out += c;
        }
        return out;
    }
    template<class T> T const* find(std::string const& key) const {
        auto& entries = column<T>();
        auto row = entries.find(owner);
        if (row == entries.end()) return nullptr;
        auto it = row->second.find(key);
        return it == row->second.end() ? nullptr : &it->second;
    }
    template<class T> void removeKeys(std::string const& prefix, bool exact) const {
        auto& entries = column<T>();
        auto row = entries.find(owner);
        if (row == entries.end()) return;
        if (exact) row->second.erase(prefix);
        else {
            auto it = row->second.lower_bound(prefix);
            while (it != row->second.end() && it->first.starts_with(prefix))
                it = row->second.erase(it);
        }
        if (row->second.empty()) entries.erase(row);
    }
    void removeAll(std::string const& prefix, bool exact) const {
        removeKeys<std::string>(prefix, exact);
        removeKeys<long long>(prefix, exact);
        removeKeys<bool>(prefix, exact);
    }
    template<class T> Row<T> snapshot() const {
        Row<T> result;
        auto const& entries = column<T>();
        auto row = entries.find(owner);
        if (row == entries.end()) return result;
        auto it = row->second.lower_bound(path);
        while (it != row->second.end() && it->first.starts_with(path)) {
            result.emplace(it->first.substr(path.size()), it->second);
            ++it;
        }
        return result;
    }
    template<class T> void restore(Row<T> const& row) const {
        for (auto const& [key, val] : row) column<T>()[owner][path + key] = val;
    }
    void mark() const {
        for (auto i = path.find('/'); i != std::string::npos; i = path.find('/', i+1))
            (*flags)[owner][path.substr(0, i+1)] = true;
    }
public:
    Tag() : temporary(std::make_shared<Storage>()), strings(&temporary->strings),
            integers(&temporary->integers), flags(&temporary->flags) {}
    Tag(Column<std::string>& s, Column<long long>& i, Column<bool>& b, std::string id)
        : strings(&s), integers(&i), flags(&b), owner(std::move(id)) {}
    Tag child(std::string const& key) const {
        Tag result(*this);
        result.path = slot(key) + "/";
        return result;
    }
    Tag ensure() const { mark(); return *this; }
    bool exists() const { return path.empty() || find<bool>(path); }
    bool contains(std::string const& key) const {
        auto k = slot(key);
        return find<std::string>(k) || find<long long>(k) || find<bool>(k) || find<bool>(k + "/");
    }
    bool clear() const {
        bool had = exists();
        removeAll(path, false);
        return had;
    }
    bool erase(std::string const& key) const {
        bool had = contains(key);
        auto k = slot(key);
        removeAll(k, true);
        removeAll(k + "/", false);
        return had;
    }
    bool copyFrom(Tag const& source) const {
        auto s = source.snapshot<std::string>();
        auto i = source.snapshot<long long>();
        auto b = source.snapshot<bool>();
        clear();
        restore(s);
        restore(i);
        restore(b);
        mark();
        return true;
    }
    template<class T> T read(std::string const& key, T fallback) const {
        auto p = find<T>(slot(key));
        return p ? *p : fallback;
    }
    template<class T> bool put(std::string const& key, T val) const {
        erase(key);
        mark();
        column<T>()[owner][slot(key)] = val;
        return true;
    }
    bool put(std::string const& key, Tag const& tag) const {
        removeAll(slot(key), true);
        return child(key).copyFrom(tag);
    }
    template<class T> T create(std::string const& key, T fallback) const {
        if (auto p = find<T>(slot(key))) return *p;
        put(key, fallback);
        return fallback;
    }
};
} // namespace mc_nbt
#include <cctype>
#include <charconv>
#include <random>
#include <string>

namespace mc_java {
inline long long parseInt(std::string const& s, long long radix) {
    if (radix < 2 || radix > 36 || s.empty()) return 0;
    int n{};
    auto end = s.data() + s.size();
    auto result = std::from_chars(s.data() + (s.front() == '+'), end, n, static_cast<int>(radix));
    return result.ec == std::errc{} && result.ptr == end ? n : 0;
}

inline bool matchesClass(std::string const& s, std::string const& chars, long long n) {
    return n >= 0 && s.size() == static_cast<std::size_t>(n) &&
           s.find_first_not_of(chars) == std::string::npos;
}

inline std::string maskText(std::string const& text, double probability, std::string const& replacement) {
    if (probability <= 0) return text;
#ifdef LL_COMPAT_HARNESS
    static thread_local std::minstd_rand generator{};
#else
    static thread_local std::minstd_rand generator{std::random_device{}()};
#endif
    std::uniform_real_distribution<double> random(0, 1);
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        auto start = i++;
        while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xc0U) == 0x80U) ++i;
        if (std::isspace(static_cast<unsigned char>(text[start])) || random(generator) > probability)
            out.append(text, start, i - start);
        else
            out += replacement;
    }
    return out;
}
} // namespace mc_java
