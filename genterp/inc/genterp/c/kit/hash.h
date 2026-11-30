/*******************************************************************************
* genterp [c/kit]                                                         hash.h
*
*   One hash, fed field by field: FNV-1a in 32 and in 64 bits at once, with
* the standard constants, to the specification of 2026.11.14 (HASH.md). It is
* not a cryptographic hash, and is not offered as one.
*   A value is never fed as its bytes lie in memory. Each field is fed low
* byte first, whatever the platform's order, so a record with no padding
* hashes as it always did on a little-endian platform and gives the same
* value on every other. Text is fed as its length, then its bytes; an array
* whose length varies as its count, then its elements.
*   A NAN IS REFUSED: feeding one marks the state, the value is still
* computed, and d_hash_refused says so. A NaN's bits are the one thing
* IEEE 754 arithmetic does not fix, so a hash over one is not the same
* everywhere. -0.0 is fed as its bits, and differs from +0.0.
*   THE KERNELS are pure arithmetic, defined here: the same text is a C
* function and, from C++14, a C++ constant expression. Two are not, since
* they read an object's bytes: d_hash_bytes, and a real's bits before C++20.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/hash.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_KIT_HASH_H
#define GENTERP_C_KIT_HASH_H 1

/*
TABLE OF CONTENTS
=================
1.  QUALIFIERS AND CONSTANTS
    ------------------------
    1.  Kernel qualifiers
         1.  D_HASH_FN
         2.  D_HASH_FN_RT
    2.  FNV-1a's constants
         1.  D_HASH_BASIS_32, D_HASH_PRIME_32
         2.  D_HASH_BASIS_64, D_HASH_PRIME_64
2.  THE STATE
    ---------
    1.  dj_hash
    2.  d_hash_start
3.  FEEDING
    -------
    1.  Unsigned integers
    2.  Signed integers and truth values
    3.  Reals
    4.  Text and bytes
4.  READING
    -------
    1.  d_hash_refused
    2.  d_hash_value32, d_hash_value64
5.  CHAINING
    --------
    1.  d_hash_chain32, d_hash_chain64
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memcpy
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint8_t ... uint64_t, UINT64_C


//==============================================================================
// 1.  QUALIFIERS AND CONSTANTS
//==============================================================================


// 1.1    Kernel qualifiers
//------------------------------------------------------------------------------
// 1.1.1
// D_HASH_FN
//   qualifier: a kernel of pure arithmetic. constexpr from C++14 when the
// header is compiled as C++; a header inline in C.
#ifdef __cplusplus
    #define D_HASH_FN               D_CONSTEXPR_CPP14 D_INLINE
#else
    #define D_HASH_FN               D_INLINE
#endif  // __cplusplus

// 1.1.2
// D_HASH_FN_RT
//   qualifier: a kernel that is never constexpr, because it reads an
// object's bytes; a header inline in both languages.
#define D_HASH_FN_RT                D_INLINE

// 1.2    FNV-1a's constants
//------------------------------------------------------------------------------
// 1.2.1
// D_HASH_BASIS_32, D_HASH_PRIME_32
//   constants: the offset basis and the prime of FNV-1a in 32 bits.
#define D_HASH_BASIS_32             ((uint32_t)2166136261u)
#define D_HASH_PRIME_32             ((uint32_t)16777619u)

// 1.2.2
// D_HASH_BASIS_64, D_HASH_PRIME_64
//   constants: the offset basis and the prime of FNV-1a in 64 bits.
#define D_HASH_BASIS_64             UINT64_C(14695981039346656037)
#define D_HASH_PRIME_64             UINT64_C(1099511628211)


//==============================================================================
// 2.  THE STATE
//==============================================================================


// 2.1    dj_hash
//------------------------------------------------------------------------------
// 2.1.1
// dj_hash
//   struct: a hash in progress, in caller storage: both widths, and whether
// a NaN was fed. Nothing is allocated.
struct dj_hash
{
    uint32_t h32;      // FNV-1a in 32 bits, so far
    uint64_t h64;      // FNV-1a in 64 bits, so far
    uint32_t refused;  // nonzero once a NaN has been fed
};

// 2.2    d_hash_start
//------------------------------------------------------------------------------

// d_hash_start
//   starts _state: both widths at their bases, nothing refused.
D_HASH_FN void
d_hash_start(
    struct dj_hash* _state
)
{
    _state->h32     = D_HASH_BASIS_32;
    _state->h64     = D_HASH_BASIS_64;
    _state->refused = 0u;

    return;
}


//==============================================================================
// 3.  FEEDING
//==============================================================================


// 3.1    Unsigned integers
//------------------------------------------------------------------------------

// d_hash_u8
//   feeds one byte: each width is XORed with it, then multiplied by its
// prime. Every other feeder comes to this one.
D_HASH_FN void
d_hash_u8(
    struct dj_hash* _state,
    uint8_t         _value
)
{
    _state->h32 = (uint32_t)((_state->h32 ^ (uint32_t)_value) *
                             D_HASH_PRIME_32);
    _state->h64 = (uint64_t)((_state->h64 ^ (uint64_t)_value) *
                             D_HASH_PRIME_64);

    return;
}

// d_hash_u16
//   feeds 16 bits, low byte first.
D_HASH_FN void
d_hash_u16(
    struct dj_hash* _state,
    uint16_t        _value
)
{
    d_hash_u8(_state, (uint8_t)(_value & 0xffu));
    d_hash_u8(_state, (uint8_t)((_value >> 8) & 0xffu));

    return;
}

// d_hash_u32
//   feeds 32 bits, low byte first.
D_HASH_FN void
d_hash_u32(
    struct dj_hash* _state,
    uint32_t        _value
)
{
    unsigned i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        d_hash_u8(_state, (uint8_t)((_value >> (8u * i)) & 0xffu));
    }

    return;
}

// d_hash_u64
//   feeds 64 bits, low byte first. A count or a length is fed by this.
D_HASH_FN void
d_hash_u64(
    struct dj_hash* _state,
    uint64_t        _value
)
{
    unsigned i = 0u;

    for (i = 0u; i < 8u; ++i)
    {
        d_hash_u8(_state, (uint8_t)((_value >> (8u * i)) & 0xffu));
    }

    return;
}

// 3.2    Signed integers and truth values
//------------------------------------------------------------------------------
// A signed integer is fed as its two's-complement bits: the conversion to
// the unsigned type of its width gives exactly those, in both languages.

// d_hash_i8
//   feeds a signed 8 bits.
D_HASH_FN void
d_hash_i8(
    struct dj_hash* _state,
    int8_t          _value
)
{
    d_hash_u8(_state, (uint8_t)_value);

    return;
}

// d_hash_i16
//   feeds a signed 16 bits.
D_HASH_FN void
d_hash_i16(
    struct dj_hash* _state,
    int16_t         _value
)
{
    d_hash_u16(_state, (uint16_t)_value);

    return;
}

// d_hash_i32
//   feeds a signed 32 bits.
D_HASH_FN void
d_hash_i32(
    struct dj_hash* _state,
    int32_t         _value
)
{
    d_hash_u32(_state, (uint32_t)_value);

    return;
}

// d_hash_i64
//   feeds a signed 64 bits.
D_HASH_FN void
d_hash_i64(
    struct dj_hash* _state,
    int64_t         _value
)
{
    d_hash_u64(_state, (uint64_t)_value);

    return;
}

// d_hash_bool
//   feeds a truth value: one byte, 0 or 1.
D_HASH_FN void
d_hash_bool(
    struct dj_hash* _state,
    bool            _value
)
{
    d_hash_u8(_state, (uint8_t)(_value ? 1u : 0u));

    return;
}

// 3.3    Reals
//------------------------------------------------------------------------------
// A real is fed as its IEEE 754 bits; nothing is rounded or formatted first.
// Reading those bits is not a constant expression before C++20, so these two
// are run-time kernels here.

// d_hash_f32
//   feeds a float's 32 bits. A NaN marks _state refused, and is fed.
D_HASH_FN_RT void
d_hash_f32(
    struct dj_hash* _state,
    float           _value
)
{
    uint32_t bits = 0u;

    memcpy(&bits, &_value, sizeof(bits));

    // a NaN is the one value that is not itself
    if (_value != _value)
    {
        _state->refused = 1u;
    }

    d_hash_u32(_state, bits);

    return;
}

// d_hash_f64
//   feeds a double's 64 bits. A NaN marks _state refused, and is fed.
D_HASH_FN_RT void
d_hash_f64(
    struct dj_hash* _state,
    double          _value
)
{
    uint64_t bits = 0u;

    memcpy(&bits, &_value, sizeof(bits));

    // a NaN is the one value that is not itself
    if (_value != _value)
    {
        _state->refused = 1u;
    }

    d_hash_u64(_state, bits);

    return;
}

// 3.4    Text and bytes
//------------------------------------------------------------------------------

// d_hash_text
//   feeds text: its length as 64 bits, then its _length bytes, with no
// terminator. So "ab" then "c" differs from "a" then "bc".
D_HASH_FN void
d_hash_text(
    struct dj_hash* _state,
    const char*     _text,
    size_t          _length
)
{
    size_t i = 0u;

    d_hash_u64(_state, (uint64_t)_length);

    for (i = 0u; i < _length; ++i)
    {
        d_hash_u8(_state, (uint8_t)(unsigned char)_text[i]);
    }

    return;
}

// d_hash_bytes
//   feeds _count bytes as they are, with no count before them: for bytes
// whose order is already defined, never for a struct's image.
D_HASH_FN_RT void
d_hash_bytes(
    struct dj_hash* _state,
    const void*     _bytes,
    size_t          _count
)
{
    const unsigned char* at = (const unsigned char*)_bytes;
    size_t               i  = 0u;

    for (i = 0u; i < _count; ++i)
    {
        d_hash_u8(_state, (uint8_t)at[i]);
    }

    return;
}


//==============================================================================
// 4.  READING
//==============================================================================


// 4.1    d_hash_refused
//------------------------------------------------------------------------------

// d_hash_refused
//   whether a NaN was fed: the value is not to be trusted where it was.
D_HASH_FN bool
d_hash_refused(
    const struct dj_hash* _state
)
{
    return (_state->refused != 0u);
}

// 4.2    d_hash_value32, d_hash_value64
//------------------------------------------------------------------------------

// d_hash_value32
//   the hash so far, in 32 bits.
D_HASH_FN uint32_t
d_hash_value32(
    const struct dj_hash* _state
)
{
    return _state->h32;
}

// d_hash_value64
//   the hash so far, in 64 bits.
D_HASH_FN uint64_t
d_hash_value64(
    const struct dj_hash* _state
)
{
    return _state->h64;
}


//==============================================================================
// 5.  CHAINING
//==============================================================================


// 5.1    d_hash_chain32, d_hash_chain64
//------------------------------------------------------------------------------

// d_hash_chain32
//   two 32-bit hashes as one: a fresh state fed the first, then the second.
D_HASH_FN uint32_t
d_hash_chain32(
    uint32_t _first,
    uint32_t _second
)
{
    struct dj_hash state = { 0u, 0u, 0u };

    d_hash_start(&state);
    d_hash_u32(&state, _first);
    d_hash_u32(&state, _second);

    return state.h32;
}

// d_hash_chain64
//   two 64-bit hashes as one: a fresh state fed the first, then the second.
D_HASH_FN uint64_t
d_hash_chain64(
    uint64_t _first,
    uint64_t _second
)
{
    struct dj_hash state = { 0u, 0u, 0u };

    d_hash_start(&state);
    d_hash_u64(&state, _first);
    d_hash_u64(&state, _second);

    return state.h64;
}


#endif  // GENTERP_C_KIT_HASH_H
