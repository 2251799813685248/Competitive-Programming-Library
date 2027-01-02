#pragma once
#ifndef ERROR_OUTPUT_HPP_
#define ERROR_OUTPUT_HPP_

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace a1073741824{

struct ErrorOutput{
    explicit ErrorOutput(std::FILE* file = stderr) : file_(file) {}

    void set_file(std::FILE* file){file_ = file;}
    void set_precision(int precision){precision_ = precision;}
    explicit operator bool() const {return good_;}

    template<class... T> bool write(const T&... values){
        return good_ && (good_ = (write_one(values) && ...));
    }

    template<class... T> bool print(const T&... values){
        return good_ && (good_ = write_line_values(values...) && put('\n'));
    }

    template<class... T> bool printflush(const T&... values){
        return print(values...) && flush();
    }

    bool flush(){return good_ && (good_ = std::fflush(file_) == 0);}

    template<class T> ErrorOutput& operator<<(const T& value){
        write(value);
        return *this;
    }

    [[noreturn]] static void stop() noexcept {std::abort();}

    template<class... T> [[noreturn]] void fail(const T&... values){
        printflush(values...);
        stop();
    }

private:
    std::FILE* file_; // Borrowed stream.
    bool good_ = true;
    int precision_ = 12;

    bool put(char ch){return std::fputc(ch, file_) != EOF;}

    bool bytes(std::string_view text){
        return text.empty() || std::fwrite(text.data(), 1, text.size(), file_) == text.size();
    }

    template<class... T> bool write_line_values(const T&... values){
        [[maybe_unused]] bool first = true;
        return (((std::exchange(first, false) || put(' ')) && write_one(values)) && ...);
    }

    template<class T> static constexpr bool indexed_range = requires(const T& value){
        value.size();
        value[0];
    };

    template<class T> static constexpr bool tuple_like = requires{
        std::tuple_size<T>::value;
    };

    template<class T> static constexpr bool integer = std::is_integral_v<T>
#if defined(__SIZEOF_INT128__)
        || std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>
#endif
        ;

    template<class T> bool write_integer(T value){
        char digits[3 * sizeof(T) + 2];
        const char* end = digits + sizeof(digits);
        char* first = digits + sizeof(digits);
        const bool negative = value < T(0);
        do {
            const int digit = static_cast<int>(value % 10);
            *--first = char('0' + (digit < 0 ? -digit : digit));
            value /= 10;
        } while (value != 0);
        if (negative) *--first = '-';
        return bytes(std::string_view(first, end - first));
    }

    template<class T> bool write_one(const T& value){
        if constexpr (std::is_same_v<T, char>){
            return put(value);
        } else if constexpr (std::is_same_v<T, bool>){
            return put(value ? '1' : '0');
        } else if constexpr (integer<T>){
            return write_integer(value);
        } else if constexpr (std::is_floating_point_v<T>){
            char text[128];
            const auto [end, error] =
                std::to_chars(text, text + sizeof(text), value, std::chars_format::fixed, precision_);
            return error == std::errc{} && bytes(std::string_view(text, end - text));
        } else if constexpr (requires{value.val;} && (requires{T::mod_value;} || requires{T::mod();})){
            return write_one(value.val);
        } else if constexpr (requires{value.numerator; value.denominator;}){
            return write_one(value.numerator) && put('/') && write_one(value.denominator);
        } else if constexpr (requires{value.c_str(); value.size();}){
            return bytes(std::string_view(value.c_str(), value.size()));
        } else if constexpr (std::is_convertible_v<const T&, std::string_view>){
            return bytes(std::string_view(value));
        } else if constexpr (indexed_range<T>){
            using Element = std::remove_cvref_t<decltype(value[0])>;
            constexpr char separator = indexed_range<Element> || tuple_like<Element> ? '\n' : ' ';
            const auto size = value.size();
            for (decltype(value.size()) i = 0; i < size; ++i){
                if ((i != 0 && !put(separator)) || !write_one(value[i])) return false;
            }
            return true;
        } else if constexpr (tuple_like<T>){
            return std::apply([&](const auto&... elements){return write_line_values(elements...);}, value);
        } else {
            static_assert(!std::is_same_v<T, T>, "Unsupported error output type");
        }
    }
};

#ifdef DEBUG_a1073741824
inline ErrorOutput out_stderr;
#ifndef ERR_LOG_a1073741824
#define ERR_LOG_a1073741824
inline ErrorOutput errlog;
#endif
#else
namespace error_output_detail{
inline ErrorOutput errlog;
}
#endif

// Always=true also reports the error and stops in builds without DEBUG_a1073741824.
template<bool Always = false, class... T>
#ifdef DEBUG_a1073741824
[[noreturn]]
#endif
void log_error([[maybe_unused]] const T&... values){
#ifdef DEBUG_a1073741824
    errlog.printflush(values...);
    ErrorOutput::stop();
#else
    if constexpr (Always){
        error_output_detail::errlog.fail(values...);
    }
#endif
}

}

#endif /* ERROR_OUTPUT_HPP_ */
