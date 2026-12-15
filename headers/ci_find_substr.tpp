// Source - https://stackoverflow.com/a/3152296
// Posted by Kirill V. Lyadvinsky, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-14, License - CC BY-SA 3.0

#include <algorithm>
#include <locale>

template<typename T>
int ci_find_substr(const T& str1, const T& str2, const std::locale& loc)
{
    using charT = typename T::value_type;

    auto it = std::search(
        str1.begin(), str1.end(),
        str2.begin(), str2.end(),
        [&loc](charT a, charT b) {
            return std::toupper(a, loc) == std::toupper(b, loc);
        });

    return it != str1.end();
    //return it != str1.end() ? static_cast<int>(it - str1.begin()) : -1;
}