#pragma once
#ifndef MATRIX_MODINT__HPP_
#define MATRIX_MODINT__HPP_

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>
#include <modint.hpp>

#if defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__)) && !defined(MATRIX_MODINT_DISABLE_SIMD)
#include <immintrin.h>
#define CPL_MATRIX_MODINT_X86_SIMD
#ifndef MATRIX_MODINT_DISABLE_AVX512
#define CPL_MATRIX_MODINT_AVX512
#endif
#endif

namespace a1073741824{

template<class T> class matrix;

namespace matrix_modint_detail {

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using u128 = __uint128_t;
using std::size_t;

template<class T> struct modulus {};
template<unsigned Mod> struct modulus<constant_modint<Mod>> {
    static constexpr u32 get() { return Mod; }
};
template<int Id> struct modulus<dynamic_modint<Id>> {
    static u32 get() { return dynamic_modint<Id>::mod(); }
};

template<class T>
concept Modint = requires { modulus<T>::get(); };

template<class Matrix> inline constexpr bool is_modint_matrix = false;
template<Modint T> inline constexpr bool is_modint_matrix<matrix<T>> = true;

struct Reduction {
    u32 mod;
    u64 reciprocal;
    u32 radix;

    explicit Reduction(u32 m)
        : mod(m), reciprocal(std::numeric_limits<u64>::max() / m),
          radix((u64{1} << 32) % m) {}

    static u32 reduce(u64 x, u32 mod, u64 reciprocal) {
        // The reciprocal gives a quotient at most one smaller than x / mod.
        const u64 q = u128{x} * reciprocal >> 64;
        const u64 r = x - q * mod;
        return r >= mod ? r - mod : r;
    }

    u32 reduce(u64 x) const { return reduce(x, mod, reciprocal); }

    u32 combine(u64 low, u64 high) const {
        return reduce(u64{reduce(high)} * radix + reduce(low));
    }
};

enum class SumMode { direct, montgomery, split };

#ifdef CPL_MATRIX_MODINT_X86_SIMD
enum class Simd { scalar, avx2, avx512 };

#ifdef CPL_MATRIX_MODINT_AVX512
inline bool has_avx512() {
    return __builtin_cpu_supports("avx512f");
}

inline __mmask16 lane_mask(int width) { return (1u << width) - 1; }
#endif

inline Simd product_simd(int inner, int cols) {
#ifdef CPL_MATRIX_MODINT_AVX512
    if ((cols < 4 ? inner >= 16 : cols >= 9 && inner >= 4) && has_avx512()) {
        return Simd::avx512;
    }
#endif
    if (inner >= (cols < 4 ? 8 : 4) && __builtin_cpu_supports("avx2")) {
        return Simd::avx2;
    }
    return Simd::scalar;
}
#endif

// RHS is packed by panels of eight or sixteen columns. Rows of the same panel are
// consecutive, so a small tile of the result can accumulate in registers.
class Product {
    static constexpr int panel_width = 8;
#ifdef CPL_MATRIX_MODINT_AVX512
    static constexpr int avx512_panel_width = 16;
#endif
    const Reduction reduction;
    const int inner;
    const int cols;
    int batch;
    SumMode mode;
    u32 inverse = 0;
    u64 bias = 0;
#ifdef CPL_MATRIX_MODINT_X86_SIMD
    const Simd simd;
#endif

public:
    Product(u32 mod, int inner, int cols)
        : reduction(mod), inner(inner), cols(cols),
          batch(static_cast<int>(std::min<u64>(
              inner, std::numeric_limits<u64>::max() / (u64{mod - 1} * (mod - 1))))),
          mode(batch == inner ? SumMode::direct : SumMode::split)
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        , simd(product_simd(inner, cols))
#endif
    {
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        if (simd != Simd::scalar && cols >= 4 && mode == SumMode::split && (mod & 1) && batch >= 4) {
            mode = SumMode::montgomery;
            inverse = mod;
            for (int j = 0; j < 4; ++j) inverse *= 2 - mod * inverse;
            // Each signed partial reduction is greater than -mod. Add this
            // multiple of mod once, before the final unsigned reduction.
            bias = u64{mod} * (1 + (inner - 1) / batch);
        }
#endif
    }

    size_t packed_size() const {
        const int width = packed_panel_width();
        return cols < 4 ? size_t(cols) * inner : panels(width) * inner * width;
    }

    template<class Row>
    void pack(u32* packed, Row row) const {
        if (cols < 4) {
            // With very few columns, vectorize along the dot product instead.
            for (int j = 0; j < cols; ++j) {
                for (int k = 0; k < inner; ++k, ++packed) {
                    std::memcpy(packed, row(k) + j, sizeof(u32));
                }
            }
            return;
        }
        const int stride = packed_panel_width();
        for (size_t panel = 0; panel < panels(stride); ++panel) {
            const int col = panel * stride;
            const int width = std::min(stride, cols - col);
            for (int k = 0; k < inner; ++k, packed += stride) {
                std::memcpy(packed, row(k) + col, width * sizeof(u32));
                if (mode == SumMode::montgomery) {
                    // Encode only the right operand so reduction yields ordinary residues.
                    for (int j = 0; j < width; ++j) {
                        packed[j] = reduction.reduce(u64{packed[j]} << 32);
                    }
                }
                std::fill(packed + width, packed + stride, 0);
            }
        }
    }

    void multiply(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        if (cols < 4) {
            if (mode == SumMode::direct) multiply_narrow<false>(dst, lhs, packed, rows);
            else multiply_narrow<true>(dst, lhs, packed, rows);
            return;
        }
#ifdef CPL_MATRIX_MODINT_AVX512
        if (simd == Simd::avx512) {
            switch (mode) {
            case SumMode::direct: multiply_avx512<SumMode::direct>(dst, lhs, packed, rows); return;
            case SumMode::montgomery: multiply_avx512<SumMode::montgomery>(dst, lhs, packed, rows); return;
            case SumMode::split: multiply_avx512<SumMode::split>(dst, lhs, packed, rows); return;
            }
        }
#endif
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        if (simd == Simd::avx2) {
            switch (mode) {
            case SumMode::direct: multiply_avx2<SumMode::direct>(dst, lhs, packed, rows); return;
            case SumMode::montgomery: multiply_avx2<SumMode::montgomery>(dst, lhs, packed, rows); return;
            case SumMode::split: multiply_avx2<SumMode::split>(dst, lhs, packed, rows); return;
            }
        }
#endif
        if (mode == SumMode::direct) multiply_scalar<u64>(dst, lhs, packed, rows);
        else multiply_scalar<u128>(dst, lhs, packed, rows);
    }

private:
    int packed_panel_width() const {
#ifdef CPL_MATRIX_MODINT_AVX512
        if (simd == Simd::avx512) return avx512_panel_width;
#endif
        return panel_width;
    }

    size_t panels(int width) const { return (size_t(cols) + width - 1) / width; }

    template<bool Split>
    void multiply_narrow(u32* dst, const u32* lhs, const u32* packed, int rows) const {
#ifdef CPL_MATRIX_MODINT_AVX512
        if (simd == Simd::avx512) {
            multiply_narrow_avx512<Split>(dst, lhs, packed, rows);
            return;
        }
#endif
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        if (simd == Simd::avx2) {
            multiply_narrow_avx2<Split>(dst, lhs, packed, rows);
            return;
        }
#endif
        using Sum = std::conditional_t<Split, u128, u64>;
        for (int i = 0; i < rows; ++i, lhs += inner) {
            const u32* rhs = packed;
            for (int j = 0; j < cols; ++j, rhs += inner, ++dst) {
                Sum sum = 0;
                for (int k = 0; k < inner; ++k) sum += u64{lhs[k]} * rhs[k];
                if constexpr (Split) *dst = reduction.combine(u32(sum), sum >> 32);
                else *dst = reduction.reduce(sum);
            }
        }
    }

    template<class Sum>
    void multiply_scalar(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        for (size_t panel = 0; panel < panels(panel_width); ++panel) {
            const int col = panel * panel_width;
            const int width = std::min(panel_width, cols - col);
            for (int i = 0; i < rows; ++i) {
                const u32* a = lhs + size_t(i) * inner;
                Sum sums[panel_width]{};
                for (int k = 0; k < inner; ++k) {
                    const u32* b = packed + size_t(k) * panel_width;
                    const u64 x = a[k];
                    for (int j = 0; j < width; ++j) sums[j] += x * b[j];
                }
                u32* c = dst + size_t(i) * cols + col;
                for (int j = 0; j < width; ++j) {
                    if constexpr (std::is_same_v<Sum, u64>) c[j] = reduction.reduce(sums[j]);
                    else c[j] = reduction.combine(u32(sums[j]), sums[j] >> 32);
                }
            }
            packed += size_t(inner) * panel_width;
        }
    }

#ifdef CPL_MATRIX_MODINT_X86_SIMD
    template<SumMode Method, size_t Lanes>
    void store_tile_row(u32* dst, int width, const u64 (&lo)[2][Lanes], const u64 (&hi)[2][Lanes]) const {
        for (int j = 0; j < width; ++j) {
            const int lane = j & 1, index = j >> 1;
            if constexpr (Method == SumMode::direct) dst[j] = reduction.reduce(lo[lane][index]);
            if constexpr (Method == SumMode::montgomery) dst[j] = reduction.reduce(hi[lane][index] + bias);
            if constexpr (Method == SumMode::split) dst[j] = reduction.combine(lo[lane][index], hi[lane][index]);
        }
    }

    __attribute__((target("avx2")))
    static u64 horizontal_sum(__m256i x) {
        const __m128i halves = _mm_add_epi64(_mm256_castsi256_si128(x), _mm256_extracti128_si256(x, 1));
        return _mm_cvtsi128_si64(_mm_add_epi64(halves, _mm_srli_si128(halves, 8)));
    }

    template<bool Split>
    __attribute__((target("avx2")))
    void multiply_narrow_avx2(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        const __m256i mask = _mm256_set1_epi64x(0xffffffff);
        for (int i = 0; i < rows; ++i, lhs += inner) {
            const u32* rhs = packed;
            for (int j = 0; j < cols; ++j, rhs += inner, ++dst) {
                __m256i low = _mm256_setzero_si256(), high = _mm256_setzero_si256();
                int k = 0;
                for (; k <= inner - 8; k += 8) {
                    const __m256i a = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(lhs + k));
                    const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(rhs + k));
                    const __m256i x = _mm256_mul_epu32(a, b);
                    const __m256i y = _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32));
                    if constexpr (Split) {
                        low = _mm256_add_epi64(low, _mm256_add_epi64(_mm256_and_si256(x, mask), _mm256_and_si256(y, mask)));
                        high = _mm256_add_epi64(high, _mm256_add_epi64(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
                    } else {
                        low = _mm256_add_epi64(low, _mm256_add_epi64(x, y));
                    }
                }
                u64 lo = horizontal_sum(low), hi = horizontal_sum(high);
                for (; k < inner; ++k) {
                    const u64 x = u64{lhs[k]} * rhs[k];
                    if constexpr (Split) {
                        lo += u32(x);
                        hi += x >> 32;
                    } else {
                        lo += x;
                    }
                }
                if constexpr (Split) *dst = reduction.combine(lo, hi);
                else *dst = reduction.reduce(lo);
            }
        }
    }

    __attribute__((target("avx2")))
    static __m256i montgomery_partial(__m256i x, __m256i inv, __m256i mod) {
        // With the positive inverse, x and q*mod have the same low word.
        // Subtract their high words without ever overflowing a 64-bit product.
        const __m256i q_mod = _mm256_mul_epu32(_mm256_mul_epu32(x, inv), mod);
        return _mm256_sub_epi64(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(q_mod, 32));
    }

    template<SumMode Method, int Rows>
    __attribute__((target("avx2")))
    void tile(u32* dst, const u32* lhs, const u32* rhs, int width) const {
        const __m256i mask = _mm256_set1_epi64x(0xffffffff);
        const __m256i inv = _mm256_set1_epi32(inverse);
        const __m256i mod = _mm256_set1_epi32(reduction.mod);
        __m256i low[Rows][2]{}, high[Rows][2]{};
        for (int k = 0; k < inner;) {
            const int end = Method == SumMode::montgomery ? k + std::min(batch, inner - k) : inner;
            for (; k < end; ++k, rhs += panel_width) {
                const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(rhs));
                const __m256i odd = _mm256_srli_epi64(b, 32);
                for (int i = 0; i < Rows; ++i) {
                    const __m256i a = _mm256_set1_epi32(lhs[size_t(i) * inner + k]);
                    const __m256i x = _mm256_mul_epu32(a, b);
                    const __m256i y = _mm256_mul_epu32(a, odd);
                    if constexpr (Method == SumMode::split) {
                        // At most INT_MAX terms of 32 bits per half fit in 64 bits.
                        low[i][0] = _mm256_add_epi64(low[i][0], _mm256_and_si256(x, mask));
                        low[i][1] = _mm256_add_epi64(low[i][1], _mm256_and_si256(y, mask));
                        high[i][0] = _mm256_add_epi64(high[i][0], _mm256_srli_epi64(x, 32));
                        high[i][1] = _mm256_add_epi64(high[i][1], _mm256_srli_epi64(y, 32));
                    } else {
                        low[i][0] = _mm256_add_epi64(low[i][0], x);
                        low[i][1] = _mm256_add_epi64(low[i][1], y);
                    }
                }
            }
            if constexpr (Method == SumMode::montgomery) {
                for (int i = 0; i < Rows; ++i) {
                    for (int lane = 0; lane < 2; ++lane) {
                        high[i][lane] = _mm256_add_epi64(high[i][lane], montgomery_partial(low[i][lane], inv, mod));
                        low[i][lane] = _mm256_setzero_si256();
                    }
                }
            }
        }
        for (int i = 0; i < Rows; ++i) {
            u32* c = dst + size_t(i) * cols;
            u64 lo[2][4], hi[2][4];
            std::memcpy(lo, low[i], sizeof(lo));
            std::memcpy(hi, high[i], sizeof(hi));
            store_tile_row<Method>(c, width, lo, hi);
        }
    }

    template<SumMode Method>
    __attribute__((target("avx2")))
    void multiply_avx2(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        constexpr int tile_rows = Method == SumMode::split ? 2 : 4;
        for (size_t panel = 0; panel < panels(panel_width); ++panel) {
            const int col = panel * panel_width;
            const int width = std::min(panel_width, cols - col);
            int i = 0;
            for (; i <= rows - tile_rows; i += tile_rows) {
                tile<Method, tile_rows>(dst + size_t(i) * cols + col, lhs + size_t(i) * inner, packed, width);
            }
            for (; i < rows; ++i) {
                tile<Method, 1>(dst + size_t(i) * cols + col, lhs + size_t(i) * inner, packed, width);
            }
            packed += size_t(inner) * panel_width;
        }
    }

#endif

#ifdef CPL_MATRIX_MODINT_AVX512
    template<bool Split>
    __attribute__((target("avx512f")))
    static void accumulate_dot_avx512(__m512i a, __m512i b, __m512i& low, __m512i& high) {
        const __m512i x = _mm512_mul_epu32(a, b);
        const __m512i y = _mm512_mul_epu32(_mm512_srli_epi64(a, 32), _mm512_srli_epi64(b, 32));
        if constexpr (Split) {
            const __m512i mask = _mm512_set1_epi64(0xffffffff);
            low = _mm512_add_epi64(low, _mm512_add_epi64(_mm512_and_si512(x, mask), _mm512_and_si512(y, mask)));
            high = _mm512_add_epi64(high, _mm512_add_epi64(_mm512_srli_epi64(x, 32), _mm512_srli_epi64(y, 32)));
        } else {
            low = _mm512_add_epi64(low, _mm512_add_epi64(x, y));
        }
    }

    template<bool Split>
    __attribute__((target("avx512f")))
    void multiply_narrow_avx512(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        const int full = inner - inner % 16;
        const __mmask16 tail = lane_mask(inner - full);
        for (int i = 0; i < rows; ++i, lhs += inner) {
            const u32* rhs = packed;
            for (int j = 0; j < cols; ++j, rhs += inner, ++dst) {
                __m512i low = _mm512_setzero_si512(), high = _mm512_setzero_si512();
                for (int k = 0; k < full; k += 16) {
                    accumulate_dot_avx512<Split>(_mm512_loadu_si512(lhs + k), _mm512_loadu_si512(rhs + k),
                                                low, high);
                }
                if (tail) {
                    accumulate_dot_avx512<Split>(_mm512_maskz_loadu_epi32(tail, lhs + full),
                                                _mm512_maskz_loadu_epi32(tail, rhs + full), low, high);
                }
                const u64 lo = _mm512_reduce_add_epi64(low);
                if constexpr (Split) *dst = reduction.combine(lo, u64(_mm512_reduce_add_epi64(high)));
                else *dst = reduction.reduce(lo);
            }
        }
    }

    __attribute__((target("avx512f")))
    static __m512i montgomery_partial_avx512(__m512i x, __m512i inv, __m512i mod) {
        const __m512i q_mod = _mm512_mul_epu32(_mm512_mul_epu32(x, inv), mod);
        return _mm512_sub_epi64(_mm512_srli_epi64(x, 32), _mm512_srli_epi64(q_mod, 32));
    }

    template<SumMode Method, int Rows>
    __attribute__((target("avx512f")))
    void tile_avx512(u32* dst, const u32* lhs, const u32* rhs, int width) const {
        const __m512i mask = _mm512_set1_epi64(0xffffffff);
        const __m512i inv = _mm512_set1_epi32(inverse);
        const __m512i mod = _mm512_set1_epi32(reduction.mod);
        __m512i low[Rows][2]{}, high[Rows][2]{};
        for (int k = 0; k < inner;) {
            const int end = Method == SumMode::montgomery ? k + std::min(batch, inner - k) : inner;
            for (; k < end; ++k, rhs += avx512_panel_width) {
                const __m512i b = _mm512_loadu_si512(rhs);
                const __m512i odd = _mm512_srli_epi64(b, 32);
                for (int i = 0; i < Rows; ++i) {
                    const __m512i a = _mm512_set1_epi32(lhs[size_t(i) * inner + k]);
                    const __m512i x = _mm512_mul_epu32(a, b);
                    const __m512i y = _mm512_mul_epu32(a, odd);
                    if constexpr (Method == SumMode::split) {
                        low[i][0] = _mm512_add_epi64(low[i][0], _mm512_and_si512(x, mask));
                        low[i][1] = _mm512_add_epi64(low[i][1], _mm512_and_si512(y, mask));
                        high[i][0] = _mm512_add_epi64(high[i][0], _mm512_srli_epi64(x, 32));
                        high[i][1] = _mm512_add_epi64(high[i][1], _mm512_srli_epi64(y, 32));
                    } else {
                        low[i][0] = _mm512_add_epi64(low[i][0], x);
                        low[i][1] = _mm512_add_epi64(low[i][1], y);
                    }
                }
            }
            if constexpr (Method == SumMode::montgomery) {
                for (int i = 0; i < Rows; ++i) {
                    for (int lane = 0; lane < 2; ++lane) {
                        high[i][lane] = _mm512_add_epi64(high[i][lane], montgomery_partial_avx512(low[i][lane], inv, mod));
                        low[i][lane] = _mm512_setzero_si512();
                    }
                }
            }
        }
        for (int i = 0; i < Rows; ++i) {
            u64 lo[2][8], hi[2][8];
            std::memcpy(lo, low[i], sizeof(lo));
            std::memcpy(hi, high[i], sizeof(hi));
            store_tile_row<Method>(dst + size_t(i) * cols, width, lo, hi);
        }
    }

    template<SumMode Method>
    __attribute__((target("avx512f")))
    void multiply_avx512(u32* dst, const u32* lhs, const u32* packed, int rows) const {
        constexpr int tile_rows = 4;
        for (size_t panel = 0; panel < panels(avx512_panel_width); ++panel) {
            const int col = panel * avx512_panel_width;
            const int width = std::min(avx512_panel_width, cols - col);
            int i = 0;
            for (; i <= rows - tile_rows; i += tile_rows) {
                tile_avx512<Method, tile_rows>(dst + size_t(i) * cols + col, lhs + size_t(i) * inner, packed, width);
            }
            for (; i < rows; ++i) {
                tile_avx512<Method, 1>(dst + size_t(i) * cols + col, lhs + size_t(i) * inner, packed, width);
            }
            packed += size_t(inner) * avx512_panel_width;
        }
    }
#endif
};

enum class RowOp { add, subtract, scale, subtract_scaled };

template<RowOp Op>
class RowKernel {
    static constexpr bool scaled = Op == RowOp::scale || Op == RowOp::subtract_scaled;
    const u32 mod;
    const u32 factor;
    const u64 reciprocal;
#ifdef CPL_MATRIX_MODINT_X86_SIMD
    const u32 shoup;
    const bool avx2;
#endif
#ifdef CPL_MATRIX_MODINT_AVX512
    const bool avx512;
#endif

public:
    RowKernel(u32 mod, u32 factor = 1)
        : mod(mod), factor(factor),
          reciprocal(scaled ? std::numeric_limits<u64>::max() / mod : 0)
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        , shoup(scaled ? (u64{factor} << 32) / mod : 0),
          avx2(mod <= (u32{1} << 31) && __builtin_cpu_supports("avx2"))
#endif
#ifdef CPL_MATRIX_MODINT_AVX512
        , avx512(mod <= (u32{1} << 31) && has_avx512())
#endif
    {}

    template<Modint Mint>
    void apply(Mint* dst, const Mint* src, int length) const {
        if constexpr (Op == RowOp::subtract_scaled) {
            if (factor == 0) return;
        }
        if constexpr (Op == RowOp::scale) {
            if (factor == 0) {
                std::fill_n(dst, length, Mint{});
                return;
            }
            if (factor == 1) {
                if (dst != src) std::copy_n(src, length, dst);
                return;
            }
        }
        int i = 0;
#ifdef CPL_MATRIX_MODINT_AVX512
        if (avx512 && length >= 16) {
            vector_apply_avx512(dst, src, length);
            return;
        }
#endif
#ifdef CPL_MATRIX_MODINT_X86_SIMD
        if (avx2 && length >= 8) {
            i = length & ~7;
            vector_apply(dst, src, i);
        }
#endif
        for (; i < length; ++i) {
            u32 rhs = src[i].val;
            if constexpr (scaled) rhs = Reduction::reduce(u64{rhs} * factor, mod, reciprocal);
            if constexpr (Op == RowOp::add) {
                const u64 sum = u64{dst[i].val} + rhs;
                dst[i].val = sum >= mod ? sum - mod : sum;
            } else if constexpr (Op == RowOp::scale) {
                dst[i].val = rhs;
            } else {
                const u32 lhs = dst[i].val;
                dst[i].val = lhs - rhs + (lhs < rhs ? mod : 0);
            }
        }
    }

private:
#ifdef CPL_MATRIX_MODINT_X86_SIMD
    template<Modint Mint>
    __attribute__((target("avx2")))
    void vector_apply(Mint* dst, const Mint* src, int length) const {
        static_assert(std::is_trivially_copyable_v<Mint> && sizeof(Mint) == sizeof(u32));
        const __m256i m = _mm256_set1_epi32(mod);
        const __m256i c = _mm256_set1_epi32(factor);
        const __m256i cq = _mm256_set1_epi32(shoup);
        for (int i = 0; i < length; i += 8) {
            __m256i rhs;
            std::memcpy(&rhs, src + i, sizeof(rhs));
            if constexpr (scaled) {
                // Shoup's precomputed quotient keeps the product in [0, 2m).
                const __m256i q0 = _mm256_srli_epi64(_mm256_mul_epu32(rhs, cq), 32);
                const __m256i q1 = _mm256_mul_epu32(_mm256_srli_epi64(rhs, 32), cq);
                const __m256i q = _mm256_blend_epi32(q0, q1, 0xaa);
                rhs = _mm256_sub_epi32(_mm256_mullo_epi32(rhs, c), _mm256_mullo_epi32(q, m));
                rhs = _mm256_min_epu32(rhs, _mm256_sub_epi32(rhs, m));
            }
            if constexpr (Op != RowOp::scale) {
                __m256i lhs;
                std::memcpy(&lhs, dst + i, sizeof(lhs));
                if constexpr (Op == RowOp::add) {
                    const __m256i sum = _mm256_add_epi32(lhs, rhs);
                    rhs = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, m));
                } else {
                    const __m256i diff = _mm256_sub_epi32(lhs, rhs);
                    rhs = _mm256_min_epu32(diff, _mm256_add_epi32(diff, m));
                }
            }
            std::memcpy(static_cast<void*>(dst + i), &rhs, sizeof(rhs));
        }
    }

#endif

#ifdef CPL_MATRIX_MODINT_AVX512
    __attribute__((target("avx512f")))
    static __m512i transform_avx512(__m512i lhs, __m512i rhs, __m512i m, __m512i c, __m512i cq) {
        if constexpr (scaled) {
            const __m512i q0 = _mm512_srli_epi64(_mm512_mul_epu32(rhs, cq), 32);
            const __m512i q1 = _mm512_mul_epu32(_mm512_srli_epi64(rhs, 32), cq);
            const __m512i q = _mm512_mask_blend_epi32(0xaaaa, q0, q1);
            rhs = _mm512_sub_epi32(_mm512_mullo_epi32(rhs, c), _mm512_mullo_epi32(q, m));
            rhs = _mm512_min_epu32(rhs, _mm512_sub_epi32(rhs, m));
        }
        if constexpr (Op == RowOp::add) {
            const __m512i sum = _mm512_add_epi32(lhs, rhs);
            return _mm512_min_epu32(sum, _mm512_sub_epi32(sum, m));
        } else if constexpr (Op == RowOp::scale) {
            return rhs;
        } else {
            const __m512i diff = _mm512_sub_epi32(lhs, rhs);
            return _mm512_min_epu32(diff, _mm512_add_epi32(diff, m));
        }
    }

    template<Modint Mint>
    __attribute__((target("avx512f")))
    void vector_apply_avx512(Mint* dst, const Mint* src, int length) const {
        static_assert(std::is_trivially_copyable_v<Mint> && sizeof(Mint) == sizeof(u32));
        const __m512i m = _mm512_set1_epi32(mod);
        const __m512i c = _mm512_set1_epi32(factor);
        const __m512i cq = _mm512_set1_epi32(shoup);
        const int full = length - length % 16;
        for (int i = 0; i < full; i += 16) {
            const __m512i rhs = _mm512_loadu_si512(src + i);
            const __m512i lhs = Op == RowOp::scale ? _mm512_setzero_si512() : _mm512_loadu_si512(dst + i);
            _mm512_storeu_si512(dst + i, transform_avx512(lhs, rhs, m, c, cq));
        }
        if (full < length) {
            const __mmask16 tail = lane_mask(length - full);
            const __m512i rhs = _mm512_maskz_loadu_epi32(tail, src + full);
            const __m512i lhs = Op == RowOp::scale ? _mm512_setzero_si512() : _mm512_maskz_loadu_epi32(tail, dst + full);
            _mm512_mask_storeu_epi32(dst + full, tail, transform_avx512(lhs, rhs, m, c, cq));
        }
    }
#endif
};

template<RowOp Op, class Matrix>
void elementwise(Matrix& lhs, const Matrix& rhs, typename Matrix::value_type factor = {}) {
    using Mint = typename Matrix::value_type;
    if (lhs.empty()) return;
    const RowKernel<Op> kernel(modulus<Mint>::get(), factor.val);
    for (int i = 0; i < lhs.H; ++i) {
        kernel.apply(lhs.M.data()[i].data(), rhs.M.data()[i].data(), lhs.W);
    }
}

template<RowOp Op, Modint Mint>
void scale_row(Mint* dst, const Mint* src, int width, Mint factor) {
    const RowKernel<Op> kernel(modulus<Mint>::get(), factor.val);
    kernel.apply(dst, src, width);
}

template<class Matrix>
void reduce_pivot(Matrix& matrix, int row, int pivot_row, int col) {
    // Earlier columns are zero in the pivot row and in all unprocessed rows.
    if (row != pivot_row) std::swap(matrix[row], matrix[pivot_row]);
    auto* pivot = matrix[row].data() + col;
    const int width = matrix.W - col;
    scale_row<RowOp::scale>(pivot, pivot, width, pivot[0].inv());
    for (int i = 0; i < matrix.H; ++i) {
        if (i == row) continue;
        auto* dst = matrix[i].data() + col;
        scale_row<RowOp::subtract_scaled>(dst, pivot, width, dst[0]);
    }
}

template<class Matrix>
void import_matrix(u32* out, const Matrix& matrix) {
    using Mint = typename Matrix::value_type;
    static_assert(std::is_trivially_copyable_v<Mint> && sizeof(Mint) == sizeof(u32));
    for (int i = 0; i < matrix.H; ++i) {
        std::memcpy(out + size_t(i) * matrix.W, matrix.M.data()[i].data(), size_t(matrix.W) * sizeof(u32));
    }
}

template<class Matrix>
void export_matrix(Matrix& matrix, const u32* in) {
    for (int i = 0; i < matrix.H; ++i) {
        std::memcpy(static_cast<void*>(matrix.M.data()[i].data()), in + size_t(i) * matrix.W,
                    size_t(matrix.W) * sizeof(u32));
    }
}

template<class Matrix>
Matrix multiply(const Matrix& lhs, const Matrix& rhs) {
    using Mint = typename Matrix::value_type;
    const u32 mod = modulus<Mint>::get();
#ifdef DEBUG_a1073741824
    assert(lhs.W == rhs.H && mod != 0);
#endif
    Matrix out(lhs.H, rhs.W, Mint{});
    if (out.empty() || lhs.W == 0 || mod == 1) return out;
    if (lhs.W == 1) {
        const Mint* row = rhs.M.data()[0].data();
        for (int i = 0; i < lhs.H; ++i) {
            const u32 factor = lhs.M.data()[i].data()[0].val;
            if (factor != 0) {
                const RowKernel<RowOp::scale> kernel(mod, factor);
                kernel.apply(out.M.data()[i].data(), row, rhs.W);
            }
        }
        return out;
    }
    if (lhs.W <= 12 && size_t(lhs.H) * rhs.W <= 32) {
        const Reduction reduction(mod);
        for (int i = 0; i < lhs.H; ++i) {
            const Mint* a = lhs.M.data()[i].data();
            Mint* c = out.M.data()[i].data();
            for (int j = 0; j < rhs.W; ++j) {
                u128 sum = 0;
                for (int k = 0; k < lhs.W; ++k) sum += u64{a[k].val} * rhs.M.data()[k].data()[j].val;
                c[j].val = sum >> 64 ? reduction.combine(u32(sum), sum >> 32) : reduction.reduce(sum);
            }
        }
        return out;
    }
    const Product product(mod, lhs.W, rhs.W);
    auto a = std::make_unique_for_overwrite<u32[]>(size_t(lhs.H) * lhs.W);
    auto b = std::make_unique_for_overwrite<u32[]>(product.packed_size());
    auto c = std::make_unique_for_overwrite<u32[]>(size_t(out.H) * out.W);
    import_matrix(a.get(), lhs);
    product.pack(b.get(), [&](int k) { return rhs.M.data()[k].data(); });
    product.multiply(c.get(), a.get(), b.get(), out.H);
    export_matrix(out, c.get());
    return out;
}

template<class Matrix>
Matrix power(Matrix base, unsigned long long exponent) {
    using Mint = typename Matrix::value_type;
    const int n = base.H;
    if (exponent == 0) return Matrix(n);
#ifdef DEBUG_a1073741824
    assert(n == base.W);
#endif
    if (n == 0 || exponent == 1) return base;
    const u32 mod = modulus<Mint>::get();
#ifdef DEBUG_a1073741824
    assert(mod != 0);
#endif
    if (mod == 1) return Matrix(n, n, Mint{});
    const Product product(mod, n, n);
    auto value = std::make_unique_for_overwrite<u32[]>(size_t(n) * n);
    auto other = std::make_unique_for_overwrite<u32[]>(size_t(n) * n);
    auto packed = std::make_unique_for_overwrite<u32[]>(product.packed_size());
    import_matrix(value.get(), base);
    std::unique_ptr<u32[]> packed_base;
    if (!std::has_single_bit(exponent)) {
        packed_base = std::make_unique_for_overwrite<u32[]>(product.packed_size());
        product.pack(packed_base.get(), [&](int k) { return value.get() + size_t(k) * n; });
    }
    for (int bit = std::bit_width(exponent) - 2; bit >= 0; --bit) {
        product.pack(packed.get(), [&](int k) { return value.get() + size_t(k) * n; });
        product.multiply(other.get(), value.get(), packed.get(), n);
        value.swap(other);
        if ((exponent >> bit) & 1) {
            product.multiply(other.get(), value.get(), packed_base.get(), n);
            value.swap(other);
        }
    }
    export_matrix(base, value.get());
    return base;
}

} // namespace matrix_modint_detail

#ifdef CPL_MATRIX_MODINT_X86_SIMD
#undef CPL_MATRIX_MODINT_X86_SIMD
#endif
#ifdef CPL_MATRIX_MODINT_AVX512
#undef CPL_MATRIX_MODINT_AVX512
#endif

}

#endif /* MATRIX_MODINT__HPP_ */
