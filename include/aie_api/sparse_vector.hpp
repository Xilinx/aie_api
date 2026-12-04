// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_SPARSE_VECTOR__HPP__
#define __AIE_API_SPARSE_VECTOR__HPP__

#include "detail/config.hpp"
#include "detail/utils.hpp"
#include "detail/vector.hpp"

#if __AIE_ARCH__ == 20

#include "detail/aie2/sparse_vector_native_types.hpp"

#elif __AIE_ARCH__ == 21

#include "detail/aie2/sparse_vector_native_types.hpp"

#elif __AIE_ARCH__ == 22

#include "detail/aie2/sparse_vector_native_types.hpp"

#endif

#include "vector.hpp"
#include "concepts.hpp"

#include <type_traits>

namespace aie {

template <ElemBaseType T, unsigned N>
    requires(arch::is(arch::Gen2))
class sparse_vector;

namespace detail {

template <typename T>
struct is_sparse_vector
{
    static constexpr bool value = false;
};

template <typename T, unsigned Elems>
struct is_sparse_vector<sparse_vector<T, Elems>>
{
    static constexpr bool value = true;
};

template <typename T, unsigned Elems>
struct sparse_vector_storage;

template <typename T, unsigned Elems>
using sparse_vector_storage_t = typename sparse_vector_storage<T, Elems>::type;

template <typename T>
struct is_valid_sparse_element_type;

template <typename T, unsigned Elems>
struct native_sparse_vector_type
{
    using type = void;
};

template <typename T, unsigned Elems>
using native_sparse_vector_type_t = typename native_sparse_vector_type<T, Elems>::type;

template <typename T>
struct native_vector_traits;

template <typename T>
concept NativeSparseVector = requires {
    typename native_vector_traits<T>::value_type;
    requires native_vector_traits<T>::elems > 0;
};

} // namespace aie::detail

template <ElemBaseType T, unsigned Elems>
    requires(arch::is(arch::Gen2))
class __AIE_API_FUNDAMENTAL_TYPE__ sparse_vector
{
private:
    template <ElemBaseType T2, unsigned Elems2>
         requires(arch::is(arch::Gen2))
    friend class sparse_vector;

public:
    using vector_storage_type = detail::sparse_vector_storage<T, Elems>;

    /** \brief Equivalent intrinsic type for the same element type and size. */
    using         native_type = detail::native_sparse_vector_type_t<T, Elems>;

    /** \brief Type that holds the actual sparse_vector's data. May be different to its native type. */
    using           storage_t = typename vector_storage_type::type;

    /** \brief Intrinsic type of pointers referring to data stored in sparse format. */
    using native_pointer_type = typename vector_storage_type::pointer_type;

    /** \brief Type of the elements in the sparse_vector. */
    using          value_type = T;

    /**
     * \brief Returns the size of each vector element in bits.
     */
    static constexpr unsigned type_bits()
    {
        return detail::type_bits_v<T>;
    }

    /**
     * \brief Returns the number of elements in the vector.
     */
    static constexpr unsigned size()
    {
        return Elems;
    }

    static constexpr unsigned sparsity_ratio()
    {
        return 2;
    }

    static constexpr unsigned mask_bits()
    {
        // 1b per byte in the mask
        return (Elems * type_bits()) / 8;
    }

    /**
     * \brief Returns the amount of decompressed data, in bits, described by a single mask in memory.
     *
     * Sparse data is stored as a sequence of groups, each one made of a mask followed by the incompressible data
     * that the mask describes. The size of these groups is architecture dependent, while memory_bits() is not, so
     * data prepared for the wrong architecture decodes silently into the wrong values. See
     * \ref sparse_buffer_streams_data_format.
     */
    static constexpr unsigned mask_group_bits()
    {
        return arch::is(arch::AIE_ML)? 512 : 128;
    }

    /**
     * \brief Returns the number of elements described by a single mask in memory.
     */
    static constexpr unsigned mask_group_elems()
    {
        return mask_group_bits() / type_bits();
    }

    /**
     * \brief Returns the number of (mask, data) groups the vector occupies in memory.
     */
    static constexpr unsigned mask_groups()
    {
        return bits() / mask_group_bits();
    }

    static constexpr unsigned bytes()
    {
        static_assert(bits() % 8 == 0);

        return bits() / 8;
    }

    static constexpr unsigned bits()
    {
        unsigned res = Elems * type_bits();

        return res;
    }

    static constexpr unsigned memory_bytes()
    {
        return memory_bits() / 8;
    }

    static constexpr unsigned memory_bits()
    {
        unsigned res = (Elems / sparsity_ratio()) * type_bits();

        res += mask_bits();

        return res;
    }

    /**
     * \brief Returns true if the element type is signed.
     */
    static constexpr bool is_signed()
    {
        return detail::is_signed_v<T>;
    }

    /**
     * \brief Returns true if the element type is a complex number.
     */
    static constexpr bool is_complex()
    {
        return detail::is_complex_v<T>;
    }

    /**
     * \brief Returns true if the element type is an integer.
     */
    static constexpr bool is_integral()
    {
        return detail::is_integral_v<T>;
    }

    /**
     * \brief Returns true if the element type is floating-point.
     */
    static constexpr bool is_floating_point()
    {
        return detail::is_floating_point_v<T>;
    }

    /**
     * \brief Default constructor. The value of the elements is undefined.
     */
    sparse_vector() = default;

    /**
     * \brief Construct a sparse_vector from internal native types.
     *
     * @param data Data used to construct the vector from.
     */
    __aie_inline
    sparse_vector(const storage_t &data) :
        data(data)
    {
    }

    /**
     * \brief Returns the value of the vector using its native type.
     */
    __aie_inline
    operator native_type() const
#if __AIE_ARCH__ == 20
        requires(size() != 128 || !std::is_same_v<T, bfloat16>)
        // No v128bfloat16_sparse in the compiler
#endif
    {
        return to_native();
    }

    /**
     * \brief Returns the value of the element on the given index.
     *
     * @warning Currently not implemented.
     *
     * @param idx Index of the element.
     */
    // TODO: can be emulated?
    __aie_inline
    value_type get(unsigned idx) const
    {
        REQUIRES_MSG(idx < Elems, "idx needs to be a valid element index");

        UNREACHABLE_MSG("Not implemented");
    }

    /**
     * \brief Updates the contents of a region of the sparse_vector.
     *
     * The updated region will contain the values in the given subvector.
     *
     * @param idx Index of the subvector to be replaced. The vector is split into Elems / ElemsIn equally sized
     *            subvectors, so valid indices range from 0 to Elems / ElemsIn - 1. This is a partition index,
     *            not an element offset. An invalid index may be reported at compile time if the value is known.
     * @param v Subvector to be written into the region.
     * @returns a reference to the updated vector.
     */
    template <unsigned ElemsIn>
    __aie_inline
    sparse_vector &insert(unsigned idx, const sparse_vector<T, ElemsIn> &v)
        requires(ElemsIn == Elems / 2 || ElemsIn == Elems)
    {
        REQUIRES_MSG(idx < Elems / ElemsIn, "idx needs to be a valid subvector index. Subvector indices split the vector into equal groups of the insert size, numbered from 0");

        if constexpr (ElemsIn == Elems) {
            data = v.data;
        }
        else {
            data[idx] = v.data;
        }

        return *this;
    }

    /**
     * \brief Returns a subvector with the contents of a region of the sparse_vector.
     *
     * @tparam ElemsOut Size of the returned subvector.
     * @param idx Index of the subvector to be returned. The vector is split into Elems / ElemsOut equally sized
     *            subvectors, so valid indices range from 0 to Elems / ElemsOut - 1. This is a partition index,
     *            not an element offset. An invalid index may be reported at compile time if the value is known.
     */
    template <unsigned Elems2>
    __aie_inline
    sparse_vector<T, Elems2> extract(unsigned idx) const
        requires(Elems2 == Elems / 2)
    {
        if constexpr (detail::utils::num_elems_v<storage_t> == 2) {
            return data[idx];
        }
#if __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22
        else if constexpr (bytes() == 256) {
            constexpr auto extract_op = []() {
                if      constexpr (std::is_same_v<value_type, int8>)     return [](auto&& v, int idx) { return ::extract_v128int8_sparse(v,    idx); };
                else if constexpr (std::is_same_v<value_type, uint8>)    return [](auto&& v, int idx) { return ::extract_v128uint8_sparse(v,   idx); };
                else if constexpr (std::is_same_v<value_type, int16>)    return [](auto&& v, int idx) { return ::extract_v64int16_sparse(v,    idx); };
                else if constexpr (std::is_same_v<value_type, uint16>)   return [](auto&& v, int idx) { return ::extract_v64uint16_sparse(v,   idx); };
#if __AIE_ARCH__ == 22
                else if constexpr (std::is_same_v<value_type, bfloat16>) return [](auto&& v, int idx) { return ::extract_v64bfloat16_sparse(v, idx); };
                else if constexpr (std::is_same_v<value_type, float16>)  return [](auto&& v, int idx) { return ::extract_v64float16_sparse(v,  idx); };
                //TODO: Enable when type support is added
                //else if constexpr (std::is_same_v<value_type, bfloat8>)  return [](auto&& v, int idx) { return ::extract_v128bfloat8_sparse(v, idx); };
                //else if constexpr (std::is_same_v<value_type, float8>)   return [](auto&& v, int idx) { return ::extract_v128float8_sparse(v,  idx); };
#endif
            }();

            return extract_op(data, idx);
        }
#endif
    }

    /**
     * \brief Returns an aie::vector containing @ref sparse_buffer_streams_data_format "partially decompressed" sparse
     * values.
     */
    __aie_inline
    vector<T, Elems / 2> extract_data() const
    // Even though this type won't be instantiate in unsupported architectures,
    // ::extract_sparse_data does not exist in AIE1 and will trigger a compiler error. 
#if __AIE_ARCH__ == 20 || __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22
    {
        if constexpr (detail::utils::num_elems_v<storage_t> == 2 || bytes() == 256) {
            vector<T, Elems / 2> ret;

            ret.template insert<Elems / 4>(0, this->extract<Elems / 2>(0).extract_data());
            ret.template insert<Elems / 4>(1, this->extract<Elems / 2>(1).extract_data());

            return ret;
        }
        else {
            return ::extract_sparse_data(data);
        }
    }
#else
        = delete;
#endif

private:
    __aie_inline
    native_type to_native() const
#if __AIE_ARCH__ == 20
        requires(size() != 128 || !std::is_same_v<T, bfloat16>)
        // No v128bfloat16_sparse in the compiler
#endif
    {
        // TODO: verify performance of the ::concat approach
        if constexpr (detail::utils::num_elems_v<storage_t> == 2)
            return ::concat(data[0], data[1]);
        else
            return data;
    }

    storage_t data;
};

/**
 * \brief Template deduction guidelines for aie::sparse_vector
 */
template <detail::NativeSparseVector T>
sparse_vector(T) -> sparse_vector<typename detail::native_vector_traits<T>::value_type, detail::native_vector_traits<T>::size>;

} // namespace aie

#endif // __AIE_API_SPARSE_VECTOR__HPP__
