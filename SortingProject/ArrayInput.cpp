#include "ArrayInput.h"

#include <charconv>
#include <sstream>

using namespace std;

expected<vector<int>, string> parseArray(string_view text)
{
    istringstream input{string{text}};
    vector<int> numbers;
    for (string token; input >> token;) {
        if (numbers.size() == 20) {
            return unexpected("Введите не больше 20 чисел.");
        }

        string_view number = token;
        if (number.starts_with('+')) {
            number.remove_prefix(1);
            if (number.empty() || number.front() < '0' || number.front() > '9') {
                return unexpected("Введите целые числа через пробел.");
            }
        }
        int value = 0;
        const char* end = number.data() + number.size();
        const auto [last, error] = from_chars(number.data(), end, value);
        if (error == errc::result_out_of_range) {
            return unexpected("Число выходит за диапазон от −2147483648 до 2147483647.");
        }
        if (error != errc{} || last != end) {
            return unexpected("Введите целые числа через пробел.");
        }
        numbers.push_back(value);
    }
    if (numbers.empty()) {
        return unexpected("Введите хотя бы одно целое число.");
    }
    return numbers;
}
