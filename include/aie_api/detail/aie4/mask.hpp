// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_AIE4_MASK__HPP__
#define __AIE_API_AIE4_MASK__HPP__

#include <algorithm>

#include "../../vector.hpp"

namespace aie::detail {

template <unsigned Elems>
struct mask_backing_storage;

template <unsigned Elems>
    requires (Elems >= 128 && utils::is_powerof2(Elems))
struct mask_backing_storage<Elems> {
    using type = vector<uint32, 16>;
};

// Identifies the mask_base for a type regardless of its default storage
// Retrieves the base type for both aie::mask and aie::detail::mask_base
template <Mask M>
struct mask_base_traits;

template <unsigned E>
    requires(std::is_base_of_v<mask_base<E, unsigned>, mask<E>>)
struct mask_base_traits<mask<E>> : mask_base_traits<mask_base<E, unsigned>> {};

template <unsigned E>
    requires(std::is_base_of_v<mask_base<E, v2uint32>, mask<E>>)
struct mask_base_traits<mask<E>> : mask_base_traits<mask_base<E, v2uint32>> {};

template <unsigned E>
    requires(std::is_base_of_v<mask_base<E, vector<uint32, 16>>, mask<E>>)
struct mask_base_traits<mask<E>> : mask_base_traits<mask_base<E, vector<uint32, 16>>> {};

template <unsigned E>
struct mask_base_traits<mask_base<E, unsigned>> {
    using type = mask_base<E, unsigned>;
    static constexpr unsigned word_bits = 32;
};

template <unsigned E>
struct mask_base_traits<mask_base<E, v2uint32>> {
    using type = mask_base<E, v2uint32>;
    static constexpr unsigned word_bits = 64;
};

template <unsigned E>
struct mask_base_traits<mask_base<E, vector<uint32, 16>>> {
    using type = mask_base<E, vector<uint32, 16>>;
    static constexpr unsigned word_bits = vector<uint32, 16>::bits();
};

template <unsigned Elems>
class mask_base<Elems, vector<uint32, 16>>
{
protected:
    template <unsigned Elems2, typename Storage2>
    friend class mask_base;

    using underlying_type = vector<uint32, 16>;
    static constexpr bool is_array_backed = false;

    static constexpr unsigned bits_per_word    = 32;
    static constexpr unsigned words_per_vector = 16;
    static constexpr unsigned bits_per_vector  = bits_per_word * words_per_vector;
    static constexpr unsigned num_words        = Elems / bits_per_word;
    static constexpr unsigned num_vectors      = (Elems + (bits_per_vector - 1)) / bits_per_vector;
    static constexpr unsigned last_vector_mask = (1u << std::clamp(num_words, 1u, words_per_vector)) - 1;

    std::array<underlying_type, num_vectors> data_;

    __aie_inline
    static constexpr unsigned get_vector_index(unsigned i)
    {
        return i / bits_per_vector;
    }

    __aie_inline
    static constexpr unsigned get_word_index(unsigned i)
    {
        return i / bits_per_word;
    }

    __aie_inline
    static constexpr unsigned get_bit_index(unsigned i)
    {
        return i % bits_per_word;
    }

    __aie_inline
    constexpr void init_from_words32(const unsigned (&words)[num_words])
    {
        utils::unroll_times<num_words>([&](auto idx) __aie_inline {
            constexpr unsigned vec_idx = get_vector_index(idx);
            data_[vec_idx].set(words[idx], idx % words_per_vector);
        });
    }

    __aie_inline
    constexpr void init_from_words64(const uint64_t (&words)[num_words / 2])
    {
        utils::unroll_times<num_words / 2>([&](unsigned idx) __aie_inline {
            constexpr unsigned vec_idx = get_vector_index(2 * idx);

            const auto tmp = __builtin_bit_cast(std::array<unsigned, 2>, words[idx]);
            data_[vec_idx].set(tmp[0], (2 * idx)     % words_per_vector);
            data_[vec_idx].set(tmp[1], (2 * idx + 1) % words_per_vector);
        });
    }

    __aie_inline
    auto convert_to_array_backed() const
    {
        auto helper = []<std::size_t... Idx>(auto arr, std::index_sequence<Idx...>) __aie_inline {
            return mask_base<Elems, unsigned>::from_uint32((::extract_elem(arr[Idx / words_per_vector],
                                                                            Idx % words_per_vector))...);
        };

        return helper(data_, std::make_index_sequence<num_words>{});
    }

private:
    explicit mask_base(const std::array<underlying_type, num_vectors> &values)
        : data_(values)
    {
    }

public:
    /**
     * Returns the number of elements in the mask
     */
    static constexpr unsigned size()
    {
        return Elems;
    }

    /**
     * Creates a mask
     *
     * @param initial_set If true, the mask is initialized with 1s, otherise it is initialized with 0s.
     */
    __aie_inline
    explicit mask_base(bool initial_set = false)
    {
        unsigned value = 0u - initial_set;
        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            data_[idx] = broadcast<uint32, 16>::run(value);
        });
    }

    mask_base(const mask_base&) = default; // copy-constructor
    mask_base& operator=(const mask_base&) = default; // copy-assignment operator

    /**
     * Construct from unsigned (32b) words. Each bit in the input words is used to initialize one of the elements in the
     * mask.
     *
     * @param w     First word used to initialize the mask.
     * @param words Rest of words used to initialize the mask.
     */
    template <typename... T>
    __aie_inline
    static mask_base from_uint32(unsigned w, T &&... words)
    {
        static_assert(sizeof...(words) + 1 == num_words);

        mask_base ret;

        ret.init_from_words32({w, words...});

        return ret;
    }

    __aie_inline
    static mask_base from_uint32(assume_zero_padding_t, unsigned w)
    {
        mask_base ret;
        ret.data_[0].push(w);
        return ret;
    }

    /**
     * Construct from unsigned (64b) words. Each bit in the input words is used to initialize one of the elements in the
     * mask.
     *
     * @param w     First word used to initialize the mask.
     * @param words Rest of words used to initialize the mask.
     */
    template <typename... T>
    __aie_inline
    static mask_base from_uint64(uint64_t w, T &&... words)
    {
        static_assert(sizeof...(words) + 1 == num_words / 2);

        mask_base ret;

        ret.init_from_words64({w, words...});

        return ret;
    }

    template <typename T, unsigned... Ns>
    __aie_inline
    static mask_base from_vector(const vector<T, Ns> &...vs)
    {
        mask_base ret;
        ret.init_from_vectors({vs... });
        return ret;
    }

    template <typename T, unsigned Elems2, unsigned N>
    __aie_inline
    constexpr void init_from_vectors(const vector<T, Elems2> (&vs)[N])
    {
        static_assert(vector<T, Elems2>::bits() <= 512);

        if constexpr (N == 1) {
            data_[0].insert(0, vs[0].template cast_to<uint32>());
        }
        else {
            utils::unroll_times<N>([&](unsigned idv) __aie_inline {
                vector v = vs[idv].template cast_to<uint32>();
                mask_base<v.bits()> m;
                m.init_from_vectors({v});
                insert(idv, m);
            });
        }
    }

    /**
     * Construct from concatenating multiple smaller masks.
     *
     * @param m     First mask used to initialize least significant elements in the new mask.
     * @param masks Other masks used to initialize the rest of the elements.
     */
    template <Mask M, unsigned N>
    __aie_inline
    static mask_base from_masks(const M (&masks)[N])
    {
        std::array<underlying_type, num_vectors> ret;

        constexpr unsigned elems_in = M::size();
        static_assert(size() == (elems_in * N));

        constexpr unsigned out_chunk_elems = std::min(Elems, underlying_type::bits());

        using mask_base_in = typename mask_base_traits<M>::type;
        constexpr unsigned base_word_bits = mask_base_traits<M>::word_bits;

        // We use ::shift_bytes instead of shuffle_down_fill::run() because there is
        // a circular dependency between aie2/shuffle.hpp and mask.hpp
        // This prevents the compiler from selecting the right class specialization

        if constexpr (base_word_bits == 32) { // note: elems_in may be greater than 32 (peano)
            constexpr unsigned in_chunk_bits = std::min(elems_in, 32u);
            // Iterate elements in reverse order and push them to the vector from the bottom
            // If we do it the other way around we may need to do a last shift adjustment
            // when the mask has less significant bits than the vector total capacity

            auto mask_it = std::rbegin(masks);
            #pragma unroll
            for (auto out_it = ret.rbegin(); out_it != ret.rend(); ++out_it) {
                auto &chunk = *out_it;

                using uint_type = utils::get_integer_type_t<false, in_chunk_bits>;

                // We are overwriting the whole vector, mark the starting value as uninitialized
                // Otherwise, a default construted mask initializes the vector to zeros
                vector<uint_type, underlying_type::bits() / in_chunk_bits>  tmp;
                if constexpr (Elems < bits_per_vector)
                    tmp = zeros<uint_type, tmp.size()>::run();

                #pragma unroll
                for (unsigned i = 0; i < out_chunk_elems; i += elems_in) {
                    auto &m = static_cast<const mask_base_in &>(*mask_it++);
                    #pragma unroll
                    for (auto in_it = m.data_.rbegin(); in_it != m.data_.rend(); ++in_it) {
                        auto in_chunk = static_cast<uint_type>(*in_it);
                        tmp.push(in_chunk);
                    }
                }

                chunk = tmp.template cast_to<uint32>();
            }
        }
        else if constexpr (base_word_bits == 64) {
            auto mask_it = std::rbegin(masks);
            #pragma unroll
            for (auto out_it = ret.rbegin(); out_it != ret.rend(); ++out_it) {
                // We are overwriting the whole vector, mark the starting value as uninitialized
                // Otherwise, a construted mask initializes the vector with a broadcast of zero
                auto &chunk = *out_it;
                if constexpr (Elems < bits_per_vector)
                    chunk = ::broadcast_zero_to_v16uint32();

                #pragma unroll
                for (unsigned j = 0; j < out_chunk_elems; j += elems_in) {
                    auto &m = static_cast<const mask_base_in &>(*mask_it++);
                    // Note: fill shuffle where fill is the result of a broadcast results on a push instruction
                    // We ought to do this because there is no 64bit shift[lr]_elem intrinsic
                    underlying_type fill = ::broadcast_to_v16uint32(m.data_);
                    chunk = ::shift(fill, chunk, underlying_type::size() - 2);
                }
            }
        }
        else {
            // We are overwriting the whole vector: mark the starting value as uninitialized
            // Otherwise, default construted mask initializes it with a broadcast of zero
            auto out_it = std::begin(ret);
            *out_it = underlying_type{};

            // Input masks use vector as storage. There are two scenarios:
            // - The mask represents more or same elements than vector bits (no padding)
            if constexpr (Elems == elems_in || underlying_type::bits() <= elems_in) {
                auto out_it = std::begin(ret);
                #pragma unroll
                for (unsigned i = 0; i < N; ++i) {
                    auto &m = static_cast<const mask_base_in &>(masks[i]);
                    out_it = std::copy(m.data_.begin(), m.data_.end(), out_it);
                }
            }
            // - The input mask represents fewer elements than vector bits (has padding)
            else {
                static_assert(mask_base_in::num_vectors == 1);

                constexpr unsigned shift_bytes = elems_in / 8;
                constexpr unsigned last_shift  = (underlying_type::bits() - Elems + elems_in) / 8;

                auto in_it = std::begin(masks);
                auto out_it = ret.begin();
                #pragma unroll
                for (unsigned i = 0; i < ret.size(); ++i) {
                    auto &out_chunk = *out_it++;

                    #pragma unroll
                    for (unsigned j = 0; j < out_chunk_elems; j += elems_in) {
                        auto &m = static_cast<const mask_base_in &>(*in_it++);
                        auto &in_chunk = m.data_[0];

                        const bool is_last = i == (ret.size() - 1)
                                          && j >= (out_chunk_elems - elems_in);
                        out_chunk = ::shift_bytes(out_chunk,
                                                  in_chunk,
                                                  is_last? last_shift : shift_bytes);
                    }
                }
            }
        }
        return mask_base(ret);
    }

    /**
     * Returns the value of the element in the given index.
     *
     * @param i Element index.
     */
    __aie_inline
    bool test(unsigned i) const
    {
        return (data_[get_vector_index(i)].get(get_word_index(i)) & (1 << get_bit_index(i))) != 0;
    }

    /**
     * Sets the value of the element in the given index to 1.
     *
     * @param i Element index.
     */
    __aie_inline
    void set(unsigned i)
    {
        underlying_type &v = data_[get_vector_index(i)];
        v.set(v.get(get_word_index(i)) | (1 << get_bit_index(i)), get_word_index(i));
    }

    /**
     * Sets the value of the element in the given index to 0.
     *
     * @param i Element index.
     */
    __aie_inline
    void clear(unsigned i)
    {
        underlying_type &v = data_[get_vector_index(i)];
        v.set(v.get(get_word_index(i)) & ~(1 << get_bit_index(i)), get_word_index(i));
    }

    /**
     * Compares whether two masks are equal.
     *
     * @param a Mask to compare against.
     */
    __aie_inline
    bool operator==(const mask_base &a) const
    {
        bool ret = true;
        constexpr unsigned m = (1u << std::min(num_words, words_per_vector)) - 1;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret = ret && (::eq(data_[idx], a.data_[idx]) & m) == m;
        });

        return ret;
    }

    /**
     * Returns the result of merging the current and the given masks using the AND operation.
     *
     * @param a Mask to merge with.
     */
    __aie_inline
    mask_base operator&(const mask_base &a) const
    {
        mask_base ret;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret.data_[idx] = ::band(data_[idx], a.data_[idx]);
        });

        return ret;
    }

    /**
     * Updates the mask with the result of merging the current with the given masks using the AND operation. Returns
     * a reference to the updated mask.
     *
     * @param a Mask to merge with.
     */
    __aie_inline
    mask_base &operator&=(const mask_base &a)
    {
        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            data_[idx] = ::band(data_[idx], a.data_[idx]);
        });

        return *this;
    }

    /**
     * Returns the result of merging the current and the given masks using the OR operation.
     *
     * @param a Mask to merge with.
     */
    __aie_inline
    mask_base operator|(const mask_base &a) const
    {
        mask_base ret;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret.data_[idx] = ::bor(data_[idx], a.data_[idx]);
        });

        return ret;
    }

    /**
     * Updates the mask with the result of merging the current and the given masks using the OR operation. Returns
     * a reference to the updated mask.
     *
     * @param a Mask to merge with.
     */
    __aie_inline
    mask_base &operator|=(const mask_base &a)
    {
        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            data_[idx] = ::bor(data_[idx], a.data_[idx]);
        });

        return *this;
    }

    /**
     * Returns a mask that contains the negation of the values of all the elements in the mask (0->1, 1->0).
     */
    __aie_inline
    mask_base operator~() const
    {
        mask_base ret;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret.data_[idx] = ::bneg(data_[idx]);
        });

        // Alternatively, we could perform an xor operation, but that would mean initialising the xor mask
        // which would have roughly the same cost.
        if constexpr (Elems < bits_per_vector) {
            auto zeros = ::broadcast_zero_to_v16uint32();
            ret.data_.back() = ::sel(zeros, ret.data_.back(), last_vector_mask);
        }

        return ret;
    }

    /**
     * Returns the result of a binary left shift of the mask. Returns a reference to the updated mask.
     *
     * @param shift Number of positions to shift the mask.
     */
    __aie_inline
    mask_base &operator<<=(unsigned shift)
    {
        //TODO: manifest check for byte shifts would allow use of shift_bytes directly on vector storage
        auto m = convert_to_array_backed();
        m <<= shift;
        insert(0, m);

        return *this;
    }

    /**
     * Returns the result of a binary left shift of the mask.
     *
     * @param shift Number of positions to shift the mask.
     */
    __aie_inline
    mask_base operator<<(unsigned shift) const
    {
        mask_base ret{*this};
        ret <<= shift;
        return ret;
    }

    /**
     * Returns the result of a binary right shift of the mask. Returns a reference to the updated mask.
     *
     * @param shift Number of positions to shift the mask.
     */
    __aie_inline
    mask_base &operator>>=(unsigned shift)
    {
        //TODO: manifest check for byte shifts would allow use of shift_bytes directly on vector storage
        auto m = convert_to_array_backed();
        m >>= shift;
        insert(0, m);

        return *this;
    }

    /**
     * Returns the result of a binary right shift of the mask.
     *
     * @param shift Number of positions to shift the mask.
     */
    __aie_inline
    mask_base operator>>(unsigned shift) const
    {
        mask_base ret{*this};
        ret >>= shift;
        return ret;
    }

    /**
     * Returns the count of elements whose value is 1.
     */
    __aie_inline
    unsigned count() const
    {
        unsigned count = 0;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            for (unsigned i = 0; i < std::min(num_words, words_per_vector); ++i)
                count += ::population_count(data_[idx].get(i));
        });

        return count;
    }

    /**
     * Returns the contents of a section of the mask in a 32b unsigned integer
     *
     * @param i Index of the section within the mask (in chunks of 32 elements)
     */
    __aie_inline
    unsigned to_uint32(unsigned i = 0) const
    {
        return data_[get_vector_index(i)].get(get_word_index(i));
    }

    /**
     * Returns the contents of a section of the mask in a 64b unsigned integer
     *
     * @param i Index of the section within the mask (in chunks of 64 elements)
     */
    __aie_inline
    uint64_t to_uint64(unsigned i = 0) const
    {
        //FIXME: CRVO-12172
        //return (uint64_t)::extract_v2uint32(data_[get_vector_index(i)], i % 64);
        return __builtin_bit_cast(uint64_t, ::extract_v2uint32(data_[get_vector_index(i)], i % 64));
    }

    /**
     * Returns the contents of a section of the mask in a 512b mask type
     *
     * @param i Index of the section within the mask (in chunks of 512 elements)
     */
    __aie_inline
    mask512 to_mask512(unsigned i = 0) const
    {
        return (mask512)data_[i];
    }

    /**
     * Returns the contents of the mask in a vector
     */
    template <unsigned Elems2>
    __aie_inline
    vector<uint32_t, Elems2> to_vector() const
    {
        constexpr unsigned num_chunks = std::max(1u, Elems2 / underlying_type::size());
        if constexpr (num_chunks == 1) {
            return data_[0].template extract<Elems2>(0);
        }
        else {
            vector<uint32_t, Elems2> ret;
            utils::unroll_times<num_chunks>([&ret,this](unsigned i) __aie_inline {
                ret.insert(i, data_[i]);
            });
            return ret;
        }
    }

    /**
     * Returns the contents of a section of the mask into a smaller mask
     *
     * @tparam ElemsOut Size of the returned mask
     *
     * @param idx Index of the section within the mask (in chunks of ElemsOut elements)
     */
    template <unsigned ElemsOut>
    __aie_inline
    mask_base<ElemsOut> extract(unsigned idx) const
    {
        static_assert(ElemsOut <= Elems);
        REQUIRES(idx < Elems / ElemsOut);

        using mask_base_out = mask_base<ElemsOut>;
        constexpr unsigned base_word_bits = mask_base_traits<mask_base_out>::word_bits;

        using vector_output_ratio = std::ratio<bits_per_vector, ElemsOut>;
        using output_word_ratio  = std::ratio<ElemsOut, bits_per_word>;

        constexpr unsigned num_elems = output_word_ratio::num;

        mask_base_out ret;

        if constexpr (ElemsOut == Elems)
            return mask_base(data_);
        else if constexpr (base_word_bits <= 64u)
        {
            // Extract element(s) from vector
            static_assert(vector_output_ratio::den == 1, "Too large uint32 mask (expected <= 512)");

            unsigned base_elem  = (idx % vector_output_ratio::num) * num_elems;
            unsigned vector_idx = idx / vector_output_ratio::num;

            using uint_type = utils::get_integer_type_t<false, std::min(ElemsOut, 32u)>;
            auto v = data_[vector_idx].template cast_to<uint_type>();

            if constexpr (base_word_bits == 32) {
                utils::unroll_times<num_elems>([&](unsigned w) __aie_inline {
                    ret.data_[w] = v.get(base_elem + w);
                });
            }
            else {
                idx = idx % vector_output_ratio::num;
                ret = mask_base_out(::extract_v2uint32(v, idx));
            }
        }
        else
        {
            if constexpr (ElemsOut < bits_per_vector) {
                constexpr unsigned out_bytes = ElemsOut / 8u;

                unsigned vector_i = idx / vector_output_ratio::num;
                unsigned chunk_i  = idx % vector_output_ratio::num;

                underlying_type zeros = ::broadcast_zero_to_v16uint32();
                if (chess_manifest(idx == (Elems / ElemsOut - 1))) {
                    // No need to mask elements: most significant bits are already zero
                    ret.data_[0] = ::shift_bytes(data_[vector_i], zeros, chunk_i * out_bytes);
                } else {
                    underlying_type fill{};
                    ret.data_[0] = ::shift_bytes(data_[vector_i], fill, chunk_i * out_bytes);
                    ret.data_[0] = ::sel(zeros, ret.data_[0], mask_base_out::last_vector_mask);
                }
            }
            // N -> 512, 1024, ...
            else {
                unsigned vector_i = idx * vector_output_ratio::den;
                constexpr unsigned num_vectors = vector_output_ratio::den;
                utils::unroll_times<num_vectors>([&](unsigned v) __aie_inline {
                    ret.data_[v] = data_[vector_i + v];
                });
            }
        }

        return ret;
    }

    /**
     * \brief Updates the contents of a region of the mask.
     *
     * The updated region will contain the values in the given submask.
     *
     * @param idx Index of the submask to be replaced.
     * @param m Submask to be written into the region.
     * @returns a reference to the updated mask.
     */
    template <unsigned ElemsIn, typename Storage2>
    __aie_inline
    constexpr mask_base& insert(unsigned idx, const mask_base<ElemsIn, Storage2>& m)
    {
        static_assert(ElemsIn <= Elems);
        REQUIRES(idx < Elems / ElemsIn);

        if constexpr (std::is_same_v<Storage2, unsigned>)
        {
            static_assert(ElemsIn <= bits_per_vector);

            constexpr unsigned num_words_in = mask_base<ElemsIn, Storage2>::num_words;
            constexpr unsigned chunk_elems = bits_per_vector / ElemsIn;

            unsigned chunk_i = idx / chunk_elems;
            unsigned lane_i  = idx % chunk_elems;

            if constexpr (ElemsIn < 32) {
                // For masks smaller than 32 elems, we must insert using the appropriate vector lane size
                using cast_elem_t = utils::get_integer_type_t</*signed*/false, std::min(32u, ElemsIn)>;

                auto tmp = data_[chunk_i].template cast_to<cast_elem_t>();
                tmp.set(static_cast<cast_elem_t>(m.to_uint32()),
                        lane_i);

                data_[chunk_i] = tmp.template cast_to<uint32>();
            }
            else {
                unsigned lane_base = lane_i * num_words_in;
                utils::unroll_times<num_words_in>([&](unsigned idy) __aie_inline {
                    data_[chunk_i].set(m.to_uint32(idy), lane_base + idy);
                });
            }
        }
        // 64b insert
        else if constexpr (std::is_same_v<Storage2, v2uint32>)
        {
            static_assert(ElemsIn == 64);
            data_[idx / 8] = ::insert(data_[idx / 8], idx % 8, m.data_);
        }
        else
        {
            using elems_ratio = std::ratio<ElemsIn, bits_per_vector>;

            if constexpr (ElemsIn == Elems)
            {
                utils::unroll_times<num_vectors>([&](unsigned idy) __aie_inline {
                    data_[idy] = m.data_[idy];
                });
            }
            // 128b, 256b insert
            else if constexpr (ElemsIn < bits_per_vector)
            {
                // Perhaps ::select would be more appropriate for 128b
                unsigned chunk_i = idx / elems_ratio::den;
                unsigned lane_i  = idx % elems_ratio::den;
                data_[chunk_i].insert(lane_i, m.data_[0].template extract<elems_ratio::den>(0));
            }
            // 512b+ insert
            else
            {
                utils::unroll_times<elems_ratio::num>([&](unsigned idy) __aie_inline {
                    data_[idx * elems_ratio::num + idy] = m.data_[idy];
                });
            }
        }

        return *this;
    }

    /**
     * Returns the count of consecutive elements, starting at the high part of the mask, whose value is 0.
     */
    __aie_inline
    constexpr unsigned clz() const
    {
        return convert_to_array_backed().clz();
    }

    /**
     * Returns a bool that says whether the value of all the elements in the mask is 0.
     */
    __aie_inline
    constexpr bool empty() const
    {
        bool ret = true;
        constexpr unsigned m = (1 << std::min(num_words, words_per_vector)) - 1;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret = ret && (::eqz(data_[idx]) & m) == m;
        });

        return ret;
    }

    /**
     * Returns a bool that says whether the value of all the elements in the mask is 1.
     */
    __aie_inline
    constexpr bool full() const
    {
        bool ret = true;
        constexpr unsigned m = (1 << std::min(num_words, words_per_vector)) - 1;

        utils::unroll_times<num_vectors>([&](unsigned idx) __aie_inline {
            ret = ret && (::eq(data_[idx], ::broadcast_to_v16uint32(0xffffffff)) & m) == m;
        });

        return ret;
    }
};

} // namespace aie::detail

#endif // __AIE_API_AIE4_MASK__HPP__

