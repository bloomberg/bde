// bsls_platform.t.cpp                                                -*-C++-*-

#include <bsls_platform.h>

#include <stdio.h>      // `printf`
#include <stdlib.h>     // `atoi`
#include <string.h>     // `strcmp`, `strlen`

#if defined(_MSC_VER)
    #include <intrin.h>
#elif (defined(__clang__) || defined(__GNUC__) || defined(__EDG__)) \
        && (BSLS_PLATFORM_CPU_X86 || BSLS_PLATFORM_CPU_X86_64)
    #include <cpuid.h>
#endif

#if BSLS_PLATFORM_CPU_X86 || BSLS_PLATFORM_CPU_X86_64
    #include <immintrin.h>
#endif

#if defined(BSLS_PLATFORM_CPU_NEON)
    #include <arm_neon.h>
#endif

using namespace BloombergLP;

// ============================================================================
//                             TEST PLAN
// ----------------------------------------------------------------------------
//                            * Overview *
// Since this component implements C++ macros, which may or may not be defined,
// there is not too much to test in this driver.  Since correctness will be
// affected by compile-time switches during the build process, any compile-time
// tests we come up with should probably reside directly in the header or
// implementation file.
// ----------------------------------------------------------------------------
// [ 1] CONCERN: exactly one compiler vendor macro is defined.
// [ 1] CONCERN: the compiler version macro is defined.
// [ 1] CONCERN: exactly one OS type macro is defined.
// [ 1] CONCERN: exactly one OS subtype macro is defined.
// [ 1] CONCERN: exactly one of each CPU macro is defined.
// [ 1] CONCERN: exactly one CPU instruction set macro is defined.
// [ 1] CONCERN: exactly one CPU register width macro is defined.
// [ 1] CONCERN: at most one CPU version macro is defined.
// [ 1] CONCERN: exactly one ENDIAN macro is set.
// [ 4] CONCERN: report definition of all platform macros.
// [ 2] BSLS_PLATFORM_IS_LITTLE_ENDIAN
// [ 2] BSLS_PLATFORM_IS_BIG_ENDIAN
// [ 3] BSLS_PLATFORM_NO_64_BIT_LITERALS
// [ 5] BSLS_PLATFORM_CPU_SSE*, BSLS_PLATFORM_CPU_AVX*
// [ 6] BSLS_PLATFORM_CPU_NEON
// ============================================================================

// ============================================================================
//                     STANDARD BSL ASSERT TEST FUNCTION
// ----------------------------------------------------------------------------

namespace {

int testStatus = 0;

void aSsErT(bool condition, const char *message, int line)
{
    if (condition) {
        printf("Error " __FILE__ "(%d): %s    (failed)\n", line, message);
        fflush(stdout);

        if (0 <= testStatus && testStatus <= 100) {
            ++testStatus;
        }
    }
}

}  // close unnamed namespace

// ============================================================================
//               STANDARD BSL TEST DRIVER MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

// BDE_VERIFY pragma: -TP19
//  This component is levelized below `bsls_bsltestutil`, so cannot directly
//  alias the standard test macros.

#define ASSERT(X) { aSsErT(!(X), #X, __LINE__); }

#define STRINGIFY2(...) "" #__VA_ARGS__
#define STRINGIFY(...) STRINGIFY2(__VA_ARGS__)

// ============================================================================
//                   SUPPORTING FUNCTIONS USED FOR TESTING
// ----------------------------------------------------------------------------

/// Return `true` if this machine is observed to be big endian, and `false`
/// otherwise.  Internally, assert that this machine is observed to be
/// either big endian or little endian.
static
bool isBigEndian()
{
    union U {
        int  d_int;
        char d_char[sizeof(int)];
    } u;

    u.d_int = 0x1;

    if (u.d_char[0] == 0x1) {
        return false;                                                 // RETURN
    }
    else if (u.d_char[sizeof(int) - 1] == 0x1) {
        return true;                                                  // RETURN
    }
    else {
        ASSERT(0);      // Neither big endian nor little endian!
    }
    return false;
}

// ----------------------------------------------------------------------------

/// Return `true` if this machine is observed to be little endian, and
/// `false` otherwise.  Internally, assert that this machine is observed to
/// be either big endian or little endian.
static
bool isLittleEndian()
{
    union U {
        int  d_int;
        char d_char[sizeof(int)];
    } u;

    u.d_int = 0x1;

    if (u.d_char[0] == 0x1) {
        return true;                                                  // RETURN
    }
    else if (u.d_char[sizeof(int) - 1] == 0x1) {
        return false;                                                 // RETURN
    }
    else {
        ASSERT(0);      // Neither big endian nor little endian!
    }
    return false;
}

// ============================================================================
//                              HELPER FUNCTIONS
// ----------------------------------------------------------------------------

namespace {

/// A statically-sized table for pointers to C strings for collecting
/// information about macros.
template <size_t t_MAX_SIZE>
class StaticStringsTable {

  public:
    // PUBLIC CONSTANTS
    static const size_t k_MAX_SIZE = t_MAX_SIZE;

  private:
    // DATA
    const char *d_name_p;          // Name for this table

    const char *d_table[k_MAX_SIZE];
    size_t      d_index;

  public:
    // CREATORS

    /// Create a new `StaticStringsTable` with the specified `name`.  The
    /// behavior is undefined unless `name` outlives the created object.
    explicit StaticStringsTable(const char *name)
    : d_name_p(name)
    , d_index(0)
    {
    }

    // MANIPULATORS

    /// If there are no more free locations in the table report that error
    /// to `stdout`.  Otherwise store the specified `string` to the next
    /// free location then increment the next free location.
    void pushBack(const char *string)
    {
        if (k_MAX_SIZE == d_index) {
            fputs(d_name_p, stdout);
            fputs(" table is full, could not store ", stdout);
            puts(string);
            aSsErT(true, "Could not store string.", __LINE__);
            return;                                                   // RETURN
        }

        d_table[d_index++] = string;
    }

    // ACCESSORS

    /// Return the string pointer at the specified `idx` position or return
    /// an error if `idx` is out of bounds.
    const char *operator[](size_t idx) const
    {
        ASSERT(idx < count());
        if (idx >= count()) {
            return "-<[* Out of Bound Access to String Table *]>-";   // RETURN
        }
        return d_table[idx];
    }

    /// Return the number of string pointers store in this object.
    size_t count() const
    {
        return d_index;
    }
};

}  // close unnamed namespace

/// Print a diagnostic message to standard output if any of the preprocessor
/// flags of interest are defined, and their value if a value had been set.  An
/// "Enter" and "Leave" message is printed unconditionally so there is some
/// report even if all of the flags are undefined.  Note that the macros are
/// organized by thematic section, and the sections are mostly sorted
/// alphanumerically except where comments indicate the reason for a different
/// ordering.
static void printFlags()
{
    StaticStringsTable<512> undefinedMacros("undefinedMacros");

/// Add the specified macro named by `X` to the list of macros to report as
/// not defined.
#define D_MACRO(X) undefinedMacros.pushBack(#X);

/// Print the name of the specified object-like macro named by `X`, and the
/// source it expands to.
#define P_MACRO(X) puts("\t  " #X ":\t" STRINGIFY(X));

    puts("printFlags: Enter");

    puts("\n  printFlags: Configuration Macros");
    puts(  "  --------------------------------");

#if defined(BDE_ACTIVATE_FUZZ_TESTING)
    P_MACRO(BDE_ACTIVATE_FUZZ_TESTING);
#else
    D_MACRO(BDE_ACTIVATE_FUZZ_TESTING);
#endif

#if defined(BDE_BUILD_SKIP_VERSION_CHECKS)
    P_MACRO(BDE_BUILD_SKIP_VERSION_CHECKS);
#else
    D_MACRO(BDE_BUILD_SKIP_VERSION_CHECKS);
#endif

#if defined(BDE_BUILD_TARGET_AGGRESSIVE_INLINE)
    P_MACRO(BDE_BUILD_TARGET_AGGRESSIVE_INLINE);
#else
    D_MACRO(BDE_BUILD_TARGET_AGGRESSIVE_INLINE);
#endif

#if defined(BDE_BUILD_TARGET_ASAN)
    P_MACRO(BDE_BUILD_TARGET_ASAN);
#else
    D_MACRO(BDE_BUILD_TARGET_ASAN);
#endif

#if defined(BDE_BUILD_TARGET_DBG)
    P_MACRO(BDE_BUILD_TARGET_DBG);
#else
    D_MACRO(BDE_BUILD_TARGET_DBG);
#endif

#if defined(BDE_BUILD_TARGET_EXC)
    P_MACRO(BDE_BUILD_TARGET_EXC);
#else
    D_MACRO(BDE_BUILD_TARGET_EXC);
#endif

#if defined(BDE_BUILD_TARGET_MT)
    P_MACRO(BDE_BUILD_TARGET_MT);
#else
    D_MACRO(BDE_BUILD_TARGET_MT);
#endif

#if defined(BDE_BUILD_TARGET_NO_EXC)
    P_MACRO(BDE_BUILD_TARGET_NO_EXC);
#else
    D_MACRO(BDE_BUILD_TARGET_NO_EXC);
#endif

#if defined(BDE_BUILD_TARGET_OPT)
    P_MACRO(BDE_BUILD_TARGET_OPT);
#else
    D_MACRO(BDE_BUILD_TARGET_OPT);
#endif

#if defined(BDE_BUILD_TARGET_SAFE)
    P_MACRO(BDE_BUILD_TARGET_SAFE);
#else
    D_MACRO(BDE_BUILD_TARGET_SAFE);
#endif

#if defined(BDE_BUILD_TARGET_SAFE_2)
    P_MACRO(BDE_BUILD_TARGET_SAFE_2);
#else
    D_MACRO(BDE_BUILD_TARGET_SAFE_2);
#endif

#if defined(BDE_BUILD_TARGET_STLPORT)
    P_MACRO(BDE_BUILD_TARGET_STLPORT);
#else
    D_MACRO(BDE_BUILD_TARGET_STLPORT);
#endif

#if defined(BDE_BUILD_TARGET_TSAN)
    P_MACRO(BDE_BUILD_TARGET_TSAN);
#else
    D_MACRO(BDE_BUILD_TARGET_TSAN);
#endif

#if defined(BDE_BUILD_TARGET_UBSAN)
    P_MACRO(BDE_BUILD_TARGET_UBSAN);
#else
    D_MACRO(BDE_BUILD_TARGET_UBSAN);
#endif

#if defined(BDE_DISABLE_COMPILER_VERSION_CHECK)
    P_MACRO(BDE_DISABLE_COMPILER_VERSION_CHECK);
#else
    D_MACRO(BDE_DISABLE_COMPILER_VERSION_CHECK);
#endif

#if defined(BDE_DONT_ALLOW_TRANSITIVE_INCLUDES)
    P_MACRO(BDE_DONT_ALLOW_TRANSITIVE_INCLUDES);
#else
    D_MACRO(BDE_DONT_ALLOW_TRANSITIVE_INCLUDES);
#endif

#if defined(BSL_DOUBLE_UNDERSCORE_XLAT)
    P_MACRO(BSL_DOUBLE_UNDERSCORE_XLAT);
#else
    D_MACRO(BSL_DOUBLE_UNDERSCORE_XLAT);
#endif

#if defined(BDE_OMIT_DEPRECATED)
    P_MACRO(BDE_OMIT_DEPRECATED);
#else
    D_MACRO(BDE_OMIT_DEPRECATED);
#endif

#if defined(BDE_OMIT_INTERNAL_DEPRECATED)
    P_MACRO(BDE_OMIT_INTERNAL_DEPRECATED);
#else
    D_MACRO(BDE_OMIT_INTERNAL_DEPRECATED);
#endif

#if defined(BDE_OPENSOURCE_PUBLICATION)
    P_MACRO(BDE_OPENSOURCE_PUBLICATION);
#else
    D_MACRO(BDE_OPENSOURCE_PUBLICATION);
#endif

#if defined(BDE_USE_ADDRESSOF)
    P_MACRO(BDE_USE_ADDRESSOF);
#else
    D_MACRO(BDE_USE_ADDRESSOF);
#endif

#if defined(BSL_USE_NATIVE_STD_IMPLEMENTATION)
    P_MACRO(BSL_USE_NATIVE_STD_IMPLEMENTATION);
#else
    D_MACRO(BSL_USE_NATIVE_STD_IMPLEMENTATION);
#endif

#if defined(BDE_USE_PROLEPTIC_DATES)
    P_MACRO(BDE_USE_PROLEPTIC_DATES);
#else
    D_MACRO(BDE_USE_PROLEPTIC_DATES);
#endif

    // TODO: we need a more robust way to report that no macros are defined for
    // a specific category.  Currently we update the magic number in the test
    // below, and do nothing for the other categories.

    if (24 == undefinedMacros.count()) {
        puts("\n      None defined");
    }

    puts("\n  printFlags: Consistency Check Macros");
    puts(  "  ------------------------------------");

#if defined(BSLS_PLATFORM_COMPILER_ERROR)
    P_MACRO(BSLS_PLATFORM_COMPILER_ERROR);
#else
    D_MACRO(BSLS_PLATFORM_COMPILER_ERROR);
#endif

#if defined(BSLS_PLATFORM_OS_SUBTYPE_COUNT)
    P_MACRO(BSLS_PLATFORM_OS_SUBTYPE_COUNT);
#else
    D_MACRO(BSLS_PLATFORM_OS_SUBTYPE_COUNT);
#endif


    puts("\n  printFlags: standard compiler state macros");
    puts(  "  ------------------------------------------");

// `__DATE__` and `__TIME__`, `__FILE__` and `__LINE__` are special case paired
// macros, not sorted with the other standard macros.
#if defined(__DATE__)
    P_MACRO(__DATE__);
#else
    D_MACRO(__DATE__);
#endif

#if defined(__TIME__)
    P_MACRO(__TIME__);
#else
    D_MACRO(__TIME__);
#endif

#if defined(__FILE__)
    P_MACRO(__FILE__);
#else
    D_MACRO(__FILE__);
#endif

#if defined(__LINE__)
    P_MACRO(__LINE__);
#else
    D_MACRO(__LINE__);
#endif

    puts("\n  printFlags: standard macros");
    puts(  "  ---------------------------");

#if defined(__cplusplus)
    P_MACRO(__cplusplus);
#else
    D_MACRO(__cplusplus);
#endif

#if defined(__has_cpp_attribute)
    // Cannot use identifier `__has_cpp_attribute` as macro argument
//  P_MACRO(__has_cpp_attribute);
#else
    D_MACRO(__has_cpp_attribute);
#endif

#if defined(__has_embed)
    // Cannot use identifier `__has_embed` as macro argument
//  P_MACRO(__has_embed);
#else
    D_MACRO(__has_embed);
#endif

#if defined(__has_include)
    // Cannot use identifier `__has_include` as macro argument
//  P_MACRO(__has_include);
#else
    D_MACRO(__has_include);
#endif

#if defined(__STDC__)
    P_MACRO(__STDC__);
#else
    D_MACRO(__STDC__);
#endif

#if defined(__STDC_HOSTED__)
    P_MACRO(__STDC_HOSTED__);
#else
    D_MACRO(__STDC_HOSTED__);
#endif

#if defined(__STDC_ISO_10646__)
    P_MACRO(__STDC_ISO_10646__);
#else
    D_MACRO(__STDC_ISO_10646__);
#endif

#if defined(__STDC_MB_MIGHT_NEQ_WC__)
    P_MACRO(__STDC_MB_MIGHT_NEQ_WC__);
#else
    D_MACRO(__STDC_MB_MIGHT_NEQ_WC__);
#endif

#if defined(__STDC_VERSION__)
    P_MACRO(__STDC_VERSION__);
#else
    D_MACRO(__STDC_VERSION__);
#endif

#if defined(__STDCPP_BFLOAT16_T__)
    P_MACRO(__STDCPP_BFLOAT16_T__);
#else
    D_MACRO(__STDCPP_BFLOAT16_T__);
#endif

#if defined(__STDCPP_DEFAULT_NEW_ALIGNMENT__)
    P_MACRO(__STDCPP_DEFAULT_NEW_ALIGNMENT__);
#else
    D_MACRO(__STDCPP_DEFAULT_NEW_ALIGNMENT__);
#endif

// These are sorted by bit width, not alphanumerically.
#if defined(__STDCPP_FLOAT16_T__)
    P_MACRO(__STDCPP_FLOAT16_T__);
#else
    D_MACRO(__STDCPP_FLOAT16_T__);
#endif

#if defined(__STDCPP_FLOAT32_T__)
    P_MACRO(__STDCPP_FLOAT32_T__);
#else
    D_MACRO(__STDCPP_FLOAT32_T__);
#endif

#if defined(__STDCPP_FLOAT64_T__)
    P_MACRO(__STDCPP_FLOAT64_T__);
#else
    D_MACRO(__STDCPP_FLOAT64_T__);
#endif

#if defined(__STDCPP_FLOAT128_T__)
    P_MACRO(__STDCPP_FLOAT128_T__);
#else
    D_MACRO(__STDCPP_FLOAT128_T__);
#endif

#if defined(__STDCPP_STRICT_POINTER_SAFETY__)
    P_MACRO(__STDCPP_STRICT_POINTER_SAFETY__);
#else
    D_MACRO(__STDCPP_STRICT_POINTER_SAFETY__);
#endif

#if defined(__STDCPP_THREADS__)
    P_MACRO(__STDCPP_THREADS__);
#else
    D_MACRO(__STDCPP_THREADS__);
#endif

    puts("\n  printFlags: bsls_platform Macros");
    puts(  "  --------------------------------");

#if defined(BSLS_PLATFORM_CMP_CLANG)
    P_MACRO(BSLS_PLATFORM_CMP_CLANG);
#else
    D_MACRO(BSLS_PLATFORM_CMP_CLANG);
#endif

#if defined(BSLS_PLATFORM_CMP_EDG)
    P_MACRO(BSLS_PLATFORM_CMP_EDG);
#else
    D_MACRO(BSLS_PLATFORM_CMP_EDG);
#endif

#if defined(BSLS_PLATFORM_CMP_GNU)
    P_MACRO(BSLS_PLATFORM_CMP_GNU);
#else
    D_MACRO(BSLS_PLATFORM_CMP_GNU);
#endif

#if defined(BSLS_PLATFORM_CMP_MSVC)
    P_MACRO(BSLS_PLATFORM_CMP_MSVC);
#else
    D_MACRO(BSLS_PLATFORM_CMP_MSVC);
#endif

#if defined(BSLS_PLATFORM_CMP_SUN)
    P_MACRO(BSLS_PLATFORM_CMP_SUN);
#else
    D_MACRO(BSLS_PLATFORM_CMP_SUN);
#endif

#if defined(BSLS_PLATFORM_CMP_VERSION)
    P_MACRO(BSLS_PLATFORM_CMP_VERSION);
#else
    D_MACRO(BSLS_PLATFORM_CMP_VERSION);
#endif

#if defined(BSLS_PLATFORM_CPU_32_BIT)
    P_MACRO(BSLS_PLATFORM_CPU_32_BIT);
#else
    D_MACRO(BSLS_PLATFORM_CPU_32_BIT);
#endif

#if defined(BSLS_PLATFORM_CPU_64_BIT)
    P_MACRO(BSLS_PLATFORM_CPU_64_BIT);
#else
    D_MACRO(BSLS_PLATFORM_CPU_64_BIT);
#endif

#if defined(BSLS_PLATFORM_CPU_ALPHA)
    P_MACRO(BSLS_PLATFORM_CPU_ALPHA);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ALPHA);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM)
    P_MACRO(BSLS_PLATFORM_CPU_ARM);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM_V5)
    P_MACRO(BSLS_PLATFORM_CPU_ARM_V5);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM_V5);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM_V6)
    P_MACRO(BSLS_PLATFORM_CPU_ARM_V6);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM_V6);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM_V7)
    P_MACRO(BSLS_PLATFORM_CPU_ARM_V7);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM_V7);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM_V8)
    P_MACRO(BSLS_PLATFORM_CPU_ARM_V8);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM_V8);
#endif

#if defined(BSLS_PLATFORM_CPU_ARM_V9)
    P_MACRO(BSLS_PLATFORM_CPU_ARM_V9);
#else
    D_MACRO(BSLS_PLATFORM_CPU_ARM_V9);
#endif

#if defined(BSLS_PLATFORM_CPU_AVX)
    P_MACRO(BSLS_PLATFORM_CPU_AVX);
#else
    D_MACRO(BSLS_PLATFORM_CPU_AVX);
#endif

#if defined(BSLS_PLATFORM_CPU_AVX2)
    P_MACRO(BSLS_PLATFORM_CPU_AVX2);
#else
    D_MACRO(BSLS_PLATFORM_CPU_AVX2);
#endif

#if defined(BSLS_PLATFORM_CPU_HPPA)
    P_MACRO(BSLS_PLATFORM_CPU_HPPA);
#else
    D_MACRO(BSLS_PLATFORM_CPU_HPPA);
#endif

#if defined(BSLS_PLATFORM_CPU_IA64)
    P_MACRO(BSLS_PLATFORM_CPU_IA64);
#else
    D_MACRO(BSLS_PLATFORM_CPU_IA64);
#endif

#if defined(BSLS_PLATFORM_CPU_INTEL)
    P_MACRO(BSLS_PLATFORM_CPU_INTEL);
#else
    D_MACRO(BSLS_PLATFORM_CPU_INTEL);
#endif

#if defined(BSLS_PLATFORM_CPU_MIPS)
    P_MACRO(BSLS_PLATFORM_CPU_MIPS);
#else
    D_MACRO(BSLS_PLATFORM_CPU_MIPS);
#endif

#if defined(BSLS_PLATFORM_CPU_NEON)
    P_MACRO(BSLS_PLATFORM_CPU_NEON);
#else
    D_MACRO(BSLS_PLATFORM_CPU_NEON);
#endif

#if defined(BSLS_PLATFORM_CPU_POWERPC)
    P_MACRO(BSLS_PLATFORM_CPU_POWERPC);
#else
    D_MACRO(BSLS_PLATFORM_CPU_POWERPC);
#endif

#if defined(BSLS_PLATFORM_CPU_SPARC)
    P_MACRO(BSLS_PLATFORM_CPU_SPARC);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SPARC);
#endif

#if defined(BSLS_PLATFORM_CPU_SPARC_32)
    P_MACRO(BSLS_PLATFORM_CPU_SPARC_32);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SPARC_32);
#endif

#if defined(BSLS_PLATFORM_CPU_SPARC_V9)
    P_MACRO(BSLS_PLATFORM_CPU_SPARC_V9);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SPARC_V9);
#endif

#if defined(BSLS_PLATFORM_CPU_SSE)
    P_MACRO(BSLS_PLATFORM_CPU_SSE);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SSE);
#endif

#if defined(BSLS_PLATFORM_CPU_SSE2)
    P_MACRO(BSLS_PLATFORM_CPU_SSE2);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SSE2);
#endif

#if defined(BSLS_PLATFORM_CPU_SSE3)
    P_MACRO(BSLS_PLATFORM_CPU_SSE3);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SSE3);
#endif

#if defined(BSLS_PLATFORM_CPU_SSE4_1)
    P_MACRO(BSLS_PLATFORM_CPU_SSE4_1);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SSE4_1);
#endif

#if defined(BSLS_PLATFORM_CPU_SSE4_2)
    P_MACRO(BSLS_PLATFORM_CPU_SSE4_2);
#else
    D_MACRO(BSLS_PLATFORM_CPU_SSE4_2);
#endif

#if defined(BSLS_PLATFORM_CPU_VER_MAJOR)
    P_MACRO(BSLS_PLATFORM_CPU_VER_MAJOR);
#else
    D_MACRO(BSLS_PLATFORM_CPU_VER_MAJOR);
#endif

#if defined(BSLS_PLATFORM_CPU_WASM)
    P_MACRO(BSLS_PLATFORM_CPU_WASM);
#else
    D_MACRO(BSLS_PLATFORM_CPU_WASM);
#endif

#if defined(BSLS_PLATFORM_CPU_X86)
    P_MACRO(BSLS_PLATFORM_CPU_X86);
#else
    D_MACRO(BSLS_PLATFORM_CPU_X86);
#endif

#if defined(BSLS_PLATFORM_CPU_X86_64)
    P_MACRO(BSLS_PLATFORM_CPU_X86_64);
#else
    D_MACRO(BSLS_PLATFORM_CPU_X86_64);
#endif

#if defined(BSLS_PLATFORM_IS_BIG_ENDIAN)
    P_MACRO(BSLS_PLATFORM_IS_BIG_ENDIAN);
#else
    D_MACRO(BSLS_PLATFORM_IS_BIG_ENDIAN);
#endif

#if defined(BSLS_PLATFORM_IS_LITTLE_ENDIAN)
    P_MACRO(BSLS_PLATFORM_IS_LITTLE_ENDIAN);
#else
    D_MACRO(BSLS_PLATFORM_IS_LITTLE_ENDIAN);
#endif

#if defined(BSLS_PLATFORM_OS_CYGWIN)
    P_MACRO(BSLS_PLATFORM_OS_CYGWIN);
#else
    D_MACRO(BSLS_PLATFORM_OS_CYGWIN);
#endif

#if defined(BSLS_PLATFORM_OS_DARWIN)
    P_MACRO(BSLS_PLATFORM_OS_DARWIN);
#else
    D_MACRO(BSLS_PLATFORM_OS_DARWIN);
#endif

#if defined(BSLS_PLATFORM_OS_EMSCRIPTEN)
    P_MACRO(BSLS_PLATFORM_OS_EMSCRIPTEN);
#else
    D_MACRO(BSLS_PLATFORM_OS_EMSCRIPTEN);
#endif

#if defined(BSLS_PLATFORM_OS_FREEBSD)
    P_MACRO(BSLS_PLATFORM_OS_FREEBSD);
#else
    D_MACRO(BSLS_PLATFORM_OS_FREEBSD);
#endif

#if defined(BSLS_PLATFORM_OS_LINUX)
    P_MACRO(BSLS_PLATFORM_OS_LINUX);
#else
    D_MACRO(BSLS_PLATFORM_OS_LINUX);
#endif

#if defined(BSLS_PLATFORM_OS_SOLARIS)
    P_MACRO(BSLS_PLATFORM_OS_SOLARIS);
#else
    D_MACRO(BSLS_PLATFORM_OS_SOLARIS);
#endif

#if defined(BSLS_PLATFORM_OS_UNIX)
    P_MACRO(BSLS_PLATFORM_OS_UNIX);
#else
    D_MACRO(BSLS_PLATFORM_OS_UNIX);
#endif

#if defined(BSLS_PLATFORM_OS_VER_MAJOR)
    P_MACRO(BSLS_PLATFORM_OS_VER_MAJOR);
#else
    D_MACRO(BSLS_PLATFORM_OS_VER_MAJOR);
#endif

#if defined(BSLS_PLATFORM_OS_VER_MINOR)
    P_MACRO(BSLS_PLATFORM_OS_VER_MINOR);
#else
    D_MACRO(BSLS_PLATFORM_OS_VER_MINOR);
#endif

// Windows API levels are sorted alphanumerically rather than trying to sort
// by release history, since the release history is not linear and the
// alphanumeric sort is more consistent with the macro names.
#if defined(BSLS_PLATFORM_OS_WIN10)
    P_MACRO(BSLS_PLATFORM_OS_WIN10);
#else
    D_MACRO(BSLS_PLATFORM_OS_WIN10);
#endif

#if defined(BSLS_PLATFORM_OS_WIN2K)
    P_MACRO(BSLS_PLATFORM_OS_WIN2K);
#else
    D_MACRO(BSLS_PLATFORM_OS_WIN2K);
#endif

#if defined(BSLS_PLATFORM_OS_WIN7)
    P_MACRO(BSLS_PLATFORM_OS_WIN7);
#else
    D_MACRO(BSLS_PLATFORM_OS_WIN7);
#endif

#if defined(BSLS_PLATFORM_OS_WIN8)
    P_MACRO(BSLS_PLATFORM_OS_WIN8);
#else
    D_MACRO(BSLS_PLATFORM_OS_WIN8);
#endif

#if defined(BSLS_PLATFORM_OS_WIN9X)
    P_MACRO(BSLS_PLATFORM_OS_WIN9X);
#else
    D_MACRO(BSLS_PLATFORM_OS_WIN9X);
#endif

#if defined(BSLS_PLATFORM_OS_WINBLUE)
    P_MACRO(BSLS_PLATFORM_OS_WINBLUE);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINBLUE);
#endif

#if defined(BSLS_PLATFORM_OS_WINDOWS)
    P_MACRO(BSLS_PLATFORM_OS_WINDOWS);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINDOWS);
#endif

#if defined(BSLS_PLATFORM_OS_WINNT)
    P_MACRO(BSLS_PLATFORM_OS_WINNT);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINNT);
#endif

#if defined(BSLS_PLATFORM_OS_WINS03)
    P_MACRO(BSLS_PLATFORM_OS_WINS03);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINS03);
#endif

#if defined(BSLS_PLATFORM_OS_WINS08)
    P_MACRO(BSLS_PLATFORM_OS_WINS08);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINS08);
#endif

#if defined(BSLS_PLATFORM_OS_WINVISTA)
    P_MACRO(BSLS_PLATFORM_OS_WINVISTA);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINVISTA);
#endif

#if defined(BSLS_PLATFORM_OS_WINXP)
    P_MACRO(BSLS_PLATFORM_OS_WINXP);
#else
    D_MACRO(BSLS_PLATFORM_OS_WINXP);
#endif


    puts("\n  printFlags: Feature Detection Macros");
    puts(  "  ------------------------------------");

#if defined(BSLS_PLATFORM_AGGRESSIVE_INLINE)
    P_MACRO(BSLS_PLATFORM_AGGRESSIVE_INLINE);
#else
    D_MACRO(BSLS_PLATFORM_AGGRESSIVE_INLINE);
#endif

#if defined(BSLS_PLATFORM_HAS_MACRO_PUSH_POP)
    P_MACRO(BSLS_PLATFORM_HAS_MACRO_PUSH_POP);
#else
    D_MACRO(BSLS_PLATFORM_HAS_MACRO_PUSH_POP);
#endif

#if defined(BSLS_PLATFORM_HAS_PRAGMA_GCC_DIAGNOSTIC)
    P_MACRO(BSLS_PLATFORM_HAS_PRAGMA_GCC_DIAGNOSTIC);
#else
    D_MACRO(BSLS_PLATFORM_HAS_PRAGMA_GCC_DIAGNOSTIC);
#endif

#if defined(BSLS_PLATFORM_NO_64_BIT_LITERALS)
    P_MACRO(BSLS_PLATFORM_NO_64_BIT_LITERALS);
#else
    D_MACRO(BSLS_PLATFORM_NO_64_BIT_LITERALS);
#endif

#if defined(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_CLANG)
    P_MACRO(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_CLANG);
#else
    D_MACRO(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_CLANG);
#endif

#if defined(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_GCC)
    P_MACRO(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_GCC);
#else
    D_MACRO(BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_GCC);
#endif


    puts("\n  printFlags: Deprecated macros for legacy support");
    puts(  "  ------------------------------------------------");

#if defined(BSLS_PLATFORM_CMP_VER_MAJOR)
    P_MACRO(BSLS_PLATFORM_CMP_VER_MAJOR);
#else
    D_MACRO(BSLS_PLATFORM_CMP_VER_MAJOR);
#endif

#if defined(BDES_PLATFORM__CMP_GNU)
    P_MACRO(BDES_PLATFORM__CMP_GNU);
#else
    D_MACRO(BDES_PLATFORM__CMP_GNU);
#endif

#if defined(BDES_PLATFORM__CMP_MSVC)
    P_MACRO(BDES_PLATFORM__CMP_MSVC);
#else
    D_MACRO(BDES_PLATFORM__CMP_MSVC);
#endif

#if defined(BDES_PLATFORM__CMP_SUN)
    P_MACRO(BDES_PLATFORM__CMP_SUN);
#else
    D_MACRO(BDES_PLATFORM__CMP_SUN);
#endif

#if defined(BDES_PLATFORM__CMP_VER_MAJOR)
    P_MACRO(BDES_PLATFORM__CMP_VER_MAJOR);
#else
    D_MACRO(BDES_PLATFORM__CMP_VER_MAJOR);
#endif

#if defined(BDES_PLATFORM__CPU_64_BIT)
    P_MACRO(BDES_PLATFORM__CPU_64_BIT);
#else
    D_MACRO(BDES_PLATFORM__CPU_64_BIT);
#endif

#if defined(BDES_PLATFORM__OS_CYGWIN)
    P_MACRO(BDES_PLATFORM__OS_CYGWIN);
#else
    D_MACRO(BDES_PLATFORM__OS_CYGWIN);
#endif

#if defined(BDES_PLATFORM__OS_DARWIN)
    P_MACRO(BDES_PLATFORM__OS_DARWIN);
#else
    D_MACRO(BDES_PLATFORM__OS_DARWIN);
#endif

#if defined(BDES_PLATFORM__OS_FREEBSD)
    P_MACRO(BDES_PLATFORM__OS_FREEBSD);
#else
    D_MACRO(BDES_PLATFORM__OS_FREEBSD);
#endif

#if defined(BDES_PLATFORM__OS_LINUX)
    P_MACRO(BDES_PLATFORM__OS_LINUX);
#else
    D_MACRO(BDES_PLATFORM__OS_LINUX);
#endif

#if defined(BDES_PLATFORM__OS_SOLARIS)
    P_MACRO(BDES_PLATFORM__OS_SOLARIS);
#else
    D_MACRO(BDES_PLATFORM__OS_SOLARIS);
#endif

#if defined(BDES_PLATFORM__OS_UNIX)
    P_MACRO(BDES_PLATFORM__OS_UNIX);
#else
    D_MACRO(BDES_PLATFORM__OS_UNIX);
#endif

#if defined(BDES_PLATFORM__OS_VER_MAJOR)
    P_MACRO(BDES_PLATFORM__OS_VER_MAJOR);
#else
    D_MACRO(BDES_PLATFORM__OS_VER_MAJOR);
#endif

#if defined(BDES_PLATFORM__OS_VER_MINOR)
    P_MACRO(BDES_PLATFORM__OS_VER_MINOR);
#else
    D_MACRO(BDES_PLATFORM__OS_VER_MINOR);
#endif

#if defined(BDES_PLATFORM__OS_WIN2K)
    P_MACRO(BDES_PLATFORM__OS_WIN2K);
#else
    D_MACRO(BDES_PLATFORM__OS_WIN2K);
#endif

#if defined(BDES_PLATFORM__OS_WIN9X)
    P_MACRO(BDES_PLATFORM__OS_WIN9X);
#else
    D_MACRO(BDES_PLATFORM__OS_WIN9X);
#endif

#if defined(BDES_PLATFORM__OS_WINDOWS)
    P_MACRO(BDES_PLATFORM__OS_WINDOWS);
#else
    D_MACRO(BDES_PLATFORM__OS_WINDOWS);
#endif

#if defined(BDES_PLATFORM__OS_WINNT)
    P_MACRO(BDES_PLATFORM__OS_WINNT);
#else
    D_MACRO(BDES_PLATFORM__OS_WINNT);
#endif

#if defined(BDES_PLATFORM__OS_WINXP)
    P_MACRO(BDES_PLATFORM__OS_WINXP);
#else
    D_MACRO(BDES_PLATFORM__OS_WINXP);
#endif

#if defined(BSLS_PLATFORM__CMP_CLANG)
    P_MACRO(BSLS_PLATFORM__CMP_CLANG);
#else
    D_MACRO(BSLS_PLATFORM__CMP_CLANG);
#endif

#if defined(BSLS_PLATFORM__CMP_EDG)
    P_MACRO(BSLS_PLATFORM__CMP_EDG);
#else
    D_MACRO(BSLS_PLATFORM__CMP_EDG);
#endif

#if defined(BSLS_PLATFORM__CMP_GNU)
    P_MACRO(BSLS_PLATFORM__CMP_GNU);
#else
    D_MACRO(BSLS_PLATFORM__CMP_GNU);
#endif

#if defined(BSLS_PLATFORM__CMP_MSVC)
    P_MACRO(BSLS_PLATFORM__CMP_MSVC);
#else
    D_MACRO(BSLS_PLATFORM__CMP_MSVC);
#endif

#if defined(BSLS_PLATFORM__CMP_SUN)
    P_MACRO(BSLS_PLATFORM__CMP_SUN);
#else
    D_MACRO(BSLS_PLATFORM__CMP_SUN);
#endif

#if defined(BSLS_PLATFORM__CMP_VERSION)
    P_MACRO(BSLS_PLATFORM__CMP_VERSION);
#else
    D_MACRO(BSLS_PLATFORM__CMP_VERSION);
#endif

#if defined(BSLS_PLATFORM__CMP_VER_MAJOR)
    P_MACRO(BSLS_PLATFORM__CMP_VER_MAJOR);
#else
    D_MACRO(BSLS_PLATFORM__CMP_VER_MAJOR);
#endif

#if defined(BSLS_PLATFORM__CPU_32_BIT)
    P_MACRO(BSLS_PLATFORM__CPU_32_BIT);
#else
    D_MACRO(BSLS_PLATFORM__CPU_32_BIT);
#endif

#if defined(BSLS_PLATFORM__CPU_64_BIT)
    P_MACRO(BSLS_PLATFORM__CPU_64_BIT);
#else
    D_MACRO(BSLS_PLATFORM__CPU_64_BIT);
#endif

#if defined(BSLS_PLATFORM__CPU_POWERPC)
    P_MACRO(BSLS_PLATFORM__CPU_POWERPC);
#else
    D_MACRO(BSLS_PLATFORM__CPU_POWERPC);
#endif

#if defined(BSLS_PLATFORM__CPU_X86)
    P_MACRO(BSLS_PLATFORM__CPU_X86);
#else
    D_MACRO(BSLS_PLATFORM__CPU_X86);
#endif

#if defined(BSLS_PLATFORM__CPU_X86_64)
    P_MACRO(BSLS_PLATFORM__CPU_X86_64);
#else
    D_MACRO(BSLS_PLATFORM__CPU_X86_64);
#endif

#if defined(BSLS_PLATFORM__IS_BIG_ENDIAN)
    P_MACRO(BSLS_PLATFORM__IS_BIG_ENDIAN);
#else
    D_MACRO(BSLS_PLATFORM__IS_BIG_ENDIAN);
#endif

#if defined(BSLS_PLATFORM__IS_LITTLE_ENDIAN)
    P_MACRO(BSLS_PLATFORM__IS_LITTLE_ENDIAN);
#else
    D_MACRO(BSLS_PLATFORM__IS_LITTLE_ENDIAN);
#endif

#if defined(BSLS_PLATFORM__OS_CYGWIN)
    P_MACRO(BSLS_PLATFORM__OS_CYGWIN);
#else
    D_MACRO(BSLS_PLATFORM__OS_CYGWIN);
#endif

#if defined(BSLS_PLATFORM__OS_DARWIN)
    P_MACRO(BSLS_PLATFORM__OS_DARWIN);
#else
    D_MACRO(BSLS_PLATFORM__OS_DARWIN);
#endif

#if defined(BSLS_PLATFORM__OS_LINUX)
    P_MACRO(BSLS_PLATFORM__OS_LINUX);
#else
    D_MACRO(BSLS_PLATFORM__OS_LINUX);
#endif

#if defined(BSLS_PLATFORM__OS_SOLARIS)
    P_MACRO(BSLS_PLATFORM__OS_SOLARIS);
#else
    D_MACRO(BSLS_PLATFORM__OS_SOLARIS);
#endif

#if defined(BSLS_PLATFORM__OS_UNIX)
    P_MACRO(BSLS_PLATFORM__OS_UNIX);
#else
    D_MACRO(BSLS_PLATFORM__OS_UNIX);
#endif

#if defined(BSLS_PLATFORM__OS_WINDOWS)
    P_MACRO(BSLS_PLATFORM__OS_WINDOWS);
#else
    D_MACRO(BSLS_PLATFORM__OS_WINDOWS);
#endif


    puts("\n  printFlags: platform macros of interest to our configuration");
    puts(  "  ------------------------------------------------------------");

#if defined(__64BIT__)
    P_MACRO(__64BIT__);
#else
    D_MACRO(__64BIT__);
#endif

#if defined(__aarch64__)
    P_MACRO(__aarch64__);
#else
    D_MACRO(__aarch64__);
#endif

#if defined(__alpha__)
    P_MACRO(__alpha__);
#else
    D_MACRO(__alpha__);
#endif

#if defined(__APPLE__)
    P_MACRO(__APPLE__);
#else
    D_MACRO(__APPLE__);
#endif

#if defined(__apple_build_version__)
    P_MACRO(__apple_build_version__);
#else
    D_MACRO(__apple_build_version__);
#endif

#if defined(__APPLE_CC__)
    P_MACRO(__APPLE_CC__);
#else
    D_MACRO(__APPLE_CC__);
#endif

#if defined(__arch64__)
    P_MACRO(__arch64__);
#else
    D_MACRO(__arch64__);
#endif

#if defined(__arm64__)
    P_MACRO(__arm64__);
#else
    D_MACRO(__arm64__);
#endif

#if defined(__arm__)
    P_MACRO(__arm__);
#else
    D_MACRO(__arm__);
#endif

#if defined(__ARM_ARCH)
    P_MACRO(__ARM_ARCH);
#else
    D_MACRO(__ARM_ARCH);
#endif

#if defined(__ARM_ARCH_5T__)
    P_MACRO(__ARM_ARCH_5T__);
#else
    D_MACRO(__ARM_ARCH_5T__);
#endif

#if defined(__ARM_ARCH_5TE__)
    P_MACRO(__ARM_ARCH_5TE__);
#else
    D_MACRO(__ARM_ARCH_5TE__);
#endif

#if defined(__ARM_ARCH_5TEJ__)
    P_MACRO(__ARM_ARCH_5TEJ__);
#else
    D_MACRO(__ARM_ARCH_5TEJ__);
#endif

#if defined(__ARM_ARCH_6__)
    P_MACRO(__ARM_ARCH_6__);
#else
    D_MACRO(__ARM_ARCH_6__);
#endif

#if defined(__ARM_ARCH_7__)
    P_MACRO(__ARM_ARCH_7__);
#else
    D_MACRO(__ARM_ARCH_7__);
#endif

#if defined(__ARM_ARCH_7A__)
    P_MACRO(__ARM_ARCH_7A__);
#else
    D_MACRO(__ARM_ARCH_7A__);
#endif

#if defined(__ARM_ARCH_7M__)
    P_MACRO(__ARM_ARCH_7M__);
#else
    D_MACRO(__ARM_ARCH_7M__);
#endif

#if defined(__ARM_ARCH_7R__)
    P_MACRO(__ARM_ARCH_7R__);
#else
    D_MACRO(__ARM_ARCH_7R__);
#endif

#if defined(__ARM_NEON)
    P_MACRO(__ARM_NEON);
#else
    D_MACRO(__ARM_NEON);
#endif

#if defined(__ARM_NEON__)
    P_MACRO(__ARM_NEON__);
#else
    D_MACRO(__ARM_NEON__);
#endif

#if defined(__ATOM__)
    P_MACRO(__ATOM__);
#else
    D_MACRO(__ATOM__);
#endif

#if defined(__AVX2__)
    P_MACRO(__AVX2__);
#else
    D_MACRO(__AVX2__);
#endif

#if defined(__AVX512BW__)
    P_MACRO(__AVX512BW__);
#else
    D_MACRO(__AVX512BW__);
#endif

#if defined(__AVX512CD__)
    P_MACRO(__AVX512CD__);
#else
    D_MACRO(__AVX512CD__);
#endif

#if defined(__AVX512DQ__)
    P_MACRO(__AVX512DQ__);
#else
    D_MACRO(__AVX512DQ__);
#endif

#if defined(__AVX512F__)
    P_MACRO(__AVX512F__);
#else
    D_MACRO(__AVX512F__);
#endif

#if defined(__AVX512VL__)
    P_MACRO(__AVX512VL__);
#else
    D_MACRO(__AVX512VL__);
#endif

#if defined(__AVX__)
    P_MACRO(__AVX__);
#else
    D_MACRO(__AVX__);
#endif

#if defined(__CHAR_UNSIGNED__)
    P_MACRO(__CHAR_UNSIGNED__);
#else
    D_MACRO(__CHAR_UNSIGNED__);
#endif

#if defined(__clang__)
    P_MACRO(__clang__);
#else
    D_MACRO(__clang__);
#endif

#if defined(__CLR_VER)
    P_MACRO(__CLR_VER);
#else
    D_MACRO(__CLR_VER);
#endif

#if defined(__cplusplus_cli)
    P_MACRO(__cplusplus_cli);
#else
    D_MACRO(__cplusplus_cli);
#endif

#if defined(__cplusplus_winrt)
    P_MACRO(__cplusplus_winrt);
#else
    D_MACRO(__cplusplus_winrt);
#endif

#if defined(__cygwin)
    P_MACRO(__cygwin);
#else
    D_MACRO(__cygwin);
#endif

#if defined(__CYGWIN__)
    P_MACRO(__CYGWIN__);
#else
    D_MACRO(__CYGWIN__);
#endif

#if defined(__EDG__)
    P_MACRO(__EDG__);
#else
    D_MACRO(__EDG__);
#endif

#if defined(__EMSCRIPTEN__)
    P_MACRO(__EMSCRIPTEN__);
#else
    D_MACRO(__EMSCRIPTEN__);
#endif

#if defined(__FreeBSD__)
    P_MACRO(__FreeBSD__);
#else
    D_MACRO(__FreeBSD__);
#endif

#if defined(__GLIBC__)
    P_MACRO(__GLIBC__);
#else
    D_MACRO(__GLIBC__);
#endif

#if defined(__GNUC__)
    P_MACRO(__GNUC__);
#else
    D_MACRO(__GNUC__);
#endif

#if defined(__GNUC_GNU_INLINE__)
    P_MACRO(__GNUC_GNU_INLINE__);
#else
    D_MACRO(__GNUC_GNU_INLINE__);
#endif

#if defined(__GNUC_PATCHLEVEL__)
    P_MACRO(__GNUC_PATCHLEVEL__);
#else
    D_MACRO(__GNUC_PATCHLEVEL__);
#endif

#if defined(__GNUC_STDC_INLINE__)
    P_MACRO(__GNUC_STDC_INLINE__);
#else
    D_MACRO(__GNUC_STDC_INLINE__);
#endif

#if defined(__GXX_EXPERIMENTAL_CXX0X__)
    P_MACRO(__GXX_EXPERIMENTAL_CXX0X__);
#else
    D_MACRO(__GXX_EXPERIMENTAL_CXX0X__);
#endif

#if defined(__hppa)
    P_MACRO(__hppa);
#else
    D_MACRO(__hppa);
#endif

#if defined(__hppa__)
    P_MACRO(__hppa__);
#else
    D_MACRO(__hppa__);
#endif

#if defined(__i386)
    P_MACRO(__i386);
#else
    D_MACRO(__i386);
#endif

#if defined(__i386__)
    P_MACRO(__i386__);
#else
    D_MACRO(__i386__);
#endif

#if defined(__INTELLISENSE__)
    P_MACRO(__INTELLISENSE__);
#else
    D_MACRO(__INTELLISENSE__);
#endif

#if defined(__ix86)
    P_MACRO(__ix86);
#else
    D_MACRO(__ix86);
#endif

#if defined(__ix86__)
    P_MACRO(__ix86__);
#else
    D_MACRO(__ix86__);
#endif

#if defined(__linux)
    P_MACRO(__linux);
#else
    D_MACRO(__linux);
#endif

#if defined(__linux__)
    P_MACRO(__linux__);
#else
    D_MACRO(__linux__);
#endif

#if defined(__mips__)
    P_MACRO(__mips__);
#else
    D_MACRO(__mips__);
#endif

#if defined(__PIC__)
    P_MACRO(__PIC__);
#else
    D_MACRO(__PIC__);
#endif

#if defined(__powerpc)
    P_MACRO(__powerpc);
#else
    D_MACRO(__powerpc);
#endif

#if defined(__POWERPC__)
    P_MACRO(__POWERPC__);
#else
    D_MACRO(__POWERPC__);
#endif

#if defined(__powerpc__)
    P_MACRO(__powerpc__);
#else
    D_MACRO(__powerpc__);
#endif

#if defined(__ppc__)
    P_MACRO(__ppc__);
#else
    D_MACRO(__ppc__);
#endif

#if defined(__SANITIZE_ADDRESS__)
    P_MACRO(__SANITIZE_ADDRESS__);
#else
    D_MACRO(__SANITIZE_ADDRESS__);
#endif

#if defined(__sparc)
    P_MACRO(__sparc);
#else
    D_MACRO(__sparc);
#endif

#if defined(__sparc64)
    P_MACRO(__sparc64);
#else
    D_MACRO(__sparc64);
#endif

#if defined(__sparc__)
    P_MACRO(__sparc__);
#else
    D_MACRO(__sparc__);
#endif

#if defined(__sparc_v9__)
    P_MACRO(__sparc_v9__);
#else
    D_MACRO(__sparc_v9__);
#endif

#if defined(__sparcv9)
    P_MACRO(__sparcv9);
#else
    D_MACRO(__sparcv9);
#endif

#if defined(__sun)
    P_MACRO(__sun);
#else
    D_MACRO(__sun);
#endif

#if defined(__SunOS_5_10)
    P_MACRO(__SunOS_5_10);
#else
    D_MACRO(__SunOS_5_10);
#endif

#if defined(__SunOS_5_11)
    P_MACRO(__SunOS_5_11);
#else
    D_MACRO(__SunOS_5_11);
#endif

#if defined(__SUNPRO_C)
    P_MACRO(__SUNPRO_C);
#else
    D_MACRO(__SUNPRO_C);
#endif

#if defined(__SUNPRO_CC)
    P_MACRO(__SUNPRO_CC);
#else
    D_MACRO(__SUNPRO_CC);
#endif

#if defined(__SVR4)
    P_MACRO(__SVR4);
#else
    D_MACRO(__SVR4);
#endif

#if defined(__svr4__)
    P_MACRO(__svr4__);
#else
    D_MACRO(__svr4__);
#endif

#if defined(__unix)
    P_MACRO(__unix);
#else
    D_MACRO(__unix);
#endif

#if defined(__unix__)
    P_MACRO(__unix__);
#else
    D_MACRO(__unix__);
#endif

#if defined(__WCHAR_UNSIGNED__)
    P_MACRO(__WCHAR_UNSIGNED__);
#else
    D_MACRO(__WCHAR_UNSIGNED__);
#endif

#if defined(__wasm__)
    P_MACRO(__wasm__);
#else
    D_MACRO(__wasm__);
#endif

#if defined(__wasm32__)
    P_MACRO(__wasm32__);
#else
    D_MACRO(__wasm32__);
#endif

#if defined(__wasm64__)
    P_MACRO(__wasm64__);
#else
    D_MACRO(__wasm64__);
#endif

#if defined(__WIN32__)
    P_MACRO(__WIN32__);
#else
    D_MACRO(__WIN32__);
#endif

#if defined(__x86_64)
    P_MACRO(__x86_64);
#else
    D_MACRO(__x86_64);
#endif

#if defined(__x86_64__)
    P_MACRO(__x86_64__);
#else
    D_MACRO(__x86_64__);
#endif

#if defined(_ARM)
    P_MACRO(_ARM);
#else
    D_MACRO(_ARM);
#endif

#if defined(_ARM64)
    P_MACRO(_ARM64);
#else
    D_MACRO(_ARM64);
#endif

#if defined(_ARM64EC)
    P_MACRO(_ARM64EC);
#else
    D_MACRO(_ARM64EC);
#endif

#if defined(_ARM_ARMV7VE)
    P_MACRO(_ARM_ARMV7VE);
#else
    D_MACRO(_ARM_ARMV7VE);
#endif

#if defined(_ARM_FP)
    P_MACRO(_ARM_FP);
#else
    D_MACRO(_ARM_FP);
#endif

#if defined(_BIG_ENDIAN)
    P_MACRO(_BIG_ENDIAN);
#else
    D_MACRO(_BIG_ENDIAN);
#endif

#if defined(_CHAR_UNSIGNED)
    P_MACRO(_CHAR_UNSIGNED);
#else
    D_MACRO(_CHAR_UNSIGNED);
#endif

#if defined(_CONTROL_FLOW_GUARD)
    P_MACRO(_CONTROL_FLOW_GUARD);
#else
    D_MACRO(_CONTROL_FLOW_GUARD);
#endif

#if defined(_CPPRTTI)
    P_MACRO(_CPPRTTI);
#else
    D_MACRO(_CPPRTTI);
#endif

#if defined(_CPPUNWIND)
    P_MACRO(_CPPUNWIND);
#else
    D_MACRO(_CPPUNWIND);
#endif

#if defined(_DLL)
    P_MACRO(_DLL);
#else
    D_MACRO(_DLL);
#endif

#if defined(_INTEGRAL_MAX_BITS)
    P_MACRO(_INTEGRAL_MAX_BITS);
#else
    D_MACRO(_INTEGRAL_MAX_BITS);
#endif

#if defined(_ISO_VOLATILE)
    P_MACRO(_ISO_VOLATILE);
#else
    D_MACRO(_ISO_VOLATILE);
#endif

#if defined(_KERNEL_MODE)
    P_MACRO(_KERNEL_MODE);
#else
    D_MACRO(_KERNEL_MODE);
#endif

#if defined(_LITTLE_ENDIAN)
    P_MACRO(_LITTLE_ENDIAN);
#else
    D_MACRO(_LITTLE_ENDIAN);
#endif

#if defined(_M_ALPHA)
    P_MACRO(_M_ALPHA);
#else
    D_MACRO(_M_ALPHA);
#endif

#if defined(_M_AMD64)
    P_MACRO(_M_AMD64);
#else
    D_MACRO(_M_AMD64);
#endif

#if defined(_M_CEE)
    P_MACRO(_M_CEE);
#else
    D_MACRO(_M_CEE);
#endif

#if defined(_M_CEE_PURE)
    P_MACRO(_M_CEE_PURE);
#else
    D_MACRO(_M_CEE_PURE);
#endif

#if defined(_M_CEE_SAFE)
    P_MACRO(_M_CEE_SAFE);
#else
    D_MACRO(_M_CEE_SAFE);
#endif

#if defined(_M_FP_CONTRACT)
    P_MACRO(_M_FP_CONTRACT);
#else
    D_MACRO(_M_FP_CONTRACT);
#endif

#if defined(_M_FP_EXCEPT)
    P_MACRO(_M_FP_EXCEPT);
#else
    D_MACRO(_M_FP_EXCEPT);
#endif

#if defined(_M_FP_FAST)
    P_MACRO(_M_FP_FAST);
#else
    D_MACRO(_M_FP_FAST);
#endif

#if defined(_M_FP_PRECISE)
    P_MACRO(_M_FP_PRECISE);
#else
    D_MACRO(_M_FP_PRECISE);
#endif

#if defined(_M_FP_STRICT)
    P_MACRO(_M_FP_STRICT);
#else
    D_MACRO(_M_FP_STRICT);
#endif

#if defined(_M_IA64)
    P_MACRO(_M_IA64);
#else
    D_MACRO(_M_IA64);
#endif

#if defined(_M_IX86)
    P_MACRO(_M_IX86);
#else
    D_MACRO(_M_IX86);
#endif

#if defined(_M_IX86_FP)
    P_MACRO(_M_IX86_FP);
#else
    D_MACRO(_M_IX86_FP);
#endif

#if defined(_M_MRX000)
    P_MACRO(_M_MRX000);
#else
    D_MACRO(_M_MRX000);
#endif

#if defined(_M_PPC)
    P_MACRO(_M_PPC);
#else
    D_MACRO(_M_PPC);
#endif

#if defined(_M_X64)
    P_MACRO(_M_X64);
#else
    D_MACRO(_M_X64);
#endif

#if defined(_MANAGED)
    P_MACRO(_MANAGED);
#else
    D_MACRO(_MANAGED);
#endif

#if defined(_MSC_BUILD)
    P_MACRO(_MSC_BUILD);
#else
    D_MACRO(_MSC_BUILD);
#endif

#if defined(_MSC_EXTENSIONS)
    P_MACRO(_MSC_EXTENSIONS);
#else
    D_MACRO(_MSC_EXTENSIONS);
#endif

#if defined(_MSC_FULL_VER)
    P_MACRO(_MSC_FULL_VER);
#else
    D_MACRO(_MSC_FULL_VER);
#endif

#if defined(_MSC_VER)
    P_MACRO(_MSC_VER);
#else
    D_MACRO(_MSC_VER);
#endif

#if defined(_MSVC_LANG)
    P_MACRO(_MSVC_LANG);
#else
    D_MACRO(_MSVC_LANG);
#endif

#if defined(_MSVC_RUNTIME_CHECKS)
    P_MACRO(_MSVC_RUNTIME_CHECKS);
#else
    D_MACRO(_MSVC_RUNTIME_CHECKS);
#endif

#if defined(_MSVC_TRADITIONAL)
    P_MACRO(_MSVC_TRADITIONAL);
#else
    D_MACRO(_MSVC_TRADITIONAL);
#endif

#if defined(_MT)
    P_MACRO(_MT);
#else
    D_MACRO(_MT);
#endif

#if defined(_NATIVE_WCHAR_T_DEFINED)
    P_MACRO(_NATIVE_WCHAR_T_DEFINED);
#else
    D_MACRO(_NATIVE_WCHAR_T_DEFINED);
#endif

#if defined(_OPENMP)
    P_MACRO(_OPENMP);
#else
    D_MACRO(_OPENMP);
#endif

#if defined(_POWER)
    P_MACRO(_POWER);
#else
    D_MACRO(_POWER);
#endif

#if defined(_PREFAST_)
    P_MACRO(_PREFAST_);
#else
    D_MACRO(_PREFAST_);
#endif

#if defined(_VC_NODEFAULTLIB)
    P_MACRO(_VC_NODEFAULTLIB);
#else
    D_MACRO(_VC_NODEFAULTLIB);
#endif

#if defined(_WCHAR_T_DEFINED)
    P_MACRO(_WCHAR_T_DEFINED);
#else
    D_MACRO(_WCHAR_T_DEFINED);
#endif

#if defined(_WIN16)
    P_MACRO(_WIN16);
#else
    D_MACRO(_WIN16);
#endif

#if defined(_WIN32)
    P_MACRO(_WIN32);
#else
    D_MACRO(_WIN32);
#endif

#if defined(_WIN32_WINDOWS)
    P_MACRO(_WIN32_WINDOWS);
#else
    D_MACRO(_WIN32_WINDOWS);
#endif

#if defined(_WIN32_WINNT)
    P_MACRO(_WIN32_WINNT);
#else
    D_MACRO(_WIN32_WINNT);
#endif

#if defined(_WIN64)
    P_MACRO(_WIN64);
#else
    D_MACRO(_WIN64);
#endif

#if defined(_WINRT_DLL)
    P_MACRO(_WINRT_DLL);
#else
    D_MACRO(_WINRT_DLL);
#endif

#if defined(cygwin)
    P_MACRO(cygwin);
#else
    D_MACRO(cygwin);
#endif

#if defined(i386)
    P_MACRO(i386);
#else
    D_MACRO(i386);
#endif

#if defined(linux)
    P_MACRO(linux);
#else
    D_MACRO(linux);
#endif

#if defined(macro)
    P_MACRO(macro);
#else
    D_MACRO(macro);
#endif

#if defined(sparc)
    P_MACRO(sparc);
#else
    D_MACRO(sparc);
#endif

#if defined(sun)
    P_MACRO(sun);
#else
    D_MACRO(sun);
#endif

#if defined(unix)
    P_MACRO(unix);
#else
    D_MACRO(unix);
#endif

#if defined(WINVER)
    P_MACRO(WINVER);
#else
    D_MACRO(WINVER);
#endif

                     // Standard library specific macros

            // GNU LIBSTDC++

#if defined(_GLIBCXX_HAVE_ALIGNED_ALLOC)
    P_MACRO(_GLIBCXX_HAVE_ALIGNED_ALLOC);
#else
    D_MACRO(_GLIBCXX_HAVE_ALIGNED_ALLOC);
#endif

#if defined(_GLIBCXX_HAVE_AT_QUICK_EXIT)
    P_MACRO(_GLIBCXX_HAVE_AT_QUICK_EXIT);
#else
    D_MACRO(_GLIBCXX_HAVE_AT_QUICK_EXIT);
#endif

#if defined(_GLIBCXX_HAVE_QUICK_EXIT)
    P_MACRO(_GLIBCXX_HAVE_QUICK_EXIT);
#else
    D_MACRO(_GLIBCXX_HAVE_QUICK_EXIT);
#endif

#if defined(_GLIBCXX_HAVE_TIMESPEC_GET)
    P_MACRO(_GLIBCXX_HAVE_TIMESPEC_GET);
#else
    D_MACRO(_GLIBCXX_HAVE_TIMESPEC_GET);
#endif

#if defined(_GLIBCXX_RELEASE)
    P_MACRO(_GLIBCXX_RELEASE);
#else
    D_MACRO(_GLIBCXX_RELEASE);
#endif

#if defined(_GLIBCXX_USE_C99)
    P_MACRO(_GLIBCXX_USE_C99);
#else
    D_MACRO(_GLIBCXX_USE_C99);
#endif

#if defined(_GLIBCXX_USE_CXX11_ABI)
    P_MACRO(_GLIBCXX_USE_CXX11_ABI);
#else
    D_MACRO(_GLIBCXX_USE_CXX11_ABI);
#endif

#if defined(_GLIBCXX_USE_DEPRECATED)
    P_MACRO(_GLIBCXX_USE_DEPRECATED);
#else
    D_MACRO(_GLIBCXX_USE_DEPRECATED);
#endif

#if defined(_GLIBCXX_USE_DUAL_ABI)
    P_MACRO(_GLIBCXX_USE_DUAL_ABI);
#else
    D_MACRO(_GLIBCXX_USE_DUAL_ABI);
#endif

        // LLVM LIBC++

#if defined(_LIBCPP_HAS_ALIGNED_ALLOC)
    P_MACRO(_LIBCPP_HAS_ALIGNED_ALLOC);
#else
    D_MACRO(_LIBCPP_HAS_ALIGNED_ALLOC);
#endif

#if defined(_LIBCPP_HAS_TIMESPEC_GET)
    P_MACRO(_LIBCPP_HAS_TIMESPEC_GET);
#else
    D_MACRO(_LIBCPP_HAS_TIMESPEC_GET);
#endif

#if defined(_LIBCPP_STD_VER)
    P_MACRO(_LIBCPP_STD_VER);
#else
    D_MACRO(_LIBCPP_STD_VER);
#endif

#if defined(_LIBCPP_VERSION)
    P_MACRO(_LIBCPP_VERSION);
#else
    D_MACRO(_LIBCPP_VERSION);
#endif

        // Microsoft STL

#if defined(_HAS_AUTO_PTR_ETC)
    P_MACRO(_HAS_AUTO_PTR_ETC);
#else
    D_MACRO(_HAS_AUTO_PTR_ETC);
#endif

#if defined(_HAS_FEATURES_REMOVED_IN_CXX20)
    P_MACRO(_HAS_FEATURES_REMOVED_IN_CXX20);
#else
    D_MACRO(_HAS_FEATURES_REMOVED_IN_CXX20);
#endif

    puts("\n\n  printFlags: UNDEFINED MACROS:");
    puts(    "  -----------------------------");

    for (size_t i = 0; i != undefinedMacros.count(); ++i) {
        fputs("\t  ", stdout);
        puts(undefinedMacros[i]);
    }

                      // Legacy hardware platforms (Itanium)

#if defined(_IA64)
    P_MACRO(_IA64);
#else
    D_MACRO(_IA64);
#endif

#if defined(__IA64__)
    P_MACRO(__IA64__);
#else
    D_MACRO(__IA64__);
#endif

#if defined(__ia64)
    P_MACRO(__ia64);
#else
    D_MACRO(__ia64);
#endif

#if defined(__ia64__)
    P_MACRO(__ia64__);
#else
    D_MACRO(__ia64__);
#endif

#if defined(_ILP32)
    P_MACRO(_ILP32);
#else
    D_MACRO(_ILP32);
#endif

#if defined(_LP64)
    P_MACRO(_LP64);
#else
    D_MACRO(_LP64);
#endif

#if defined(__LP64__)
    P_MACRO(__LP64__);
#else
    D_MACRO(__LP64__);
#endif

    puts("\n\nprintFlags: Leave");

        // Clean up locally scoped macros
#undef D_MACRO
#undef P_MACRO
}

#ifdef _WIN32
    #define cpuid(info, x) __cpuidex(info, x, 0)
#elif (defined(__clang__) || defined(__GNUC__) || defined(__EDG__)) \
        && (BSLS_PLATFORM_CPU_X86 || BSLS_PLATFORM_CPU_X86_64)
    /// Load into the specified `info` the results of the intrinsic
    /// `__cpuid_count` command invoked with the specified `infoType` for
    /// the `level` parameter and zero for `count` the parameter.  Note
    /// that this intrinsic command provides information on the instruction
    /// sets supported by the processor.
    void cpuid(int info[4], int infoType)
    {
        __cpuid_count(infoType, 0, info[0], info[1], info[2], info[3]);
    }
#else
    void cpuid(int info[4], int)
        // Load zero into each element of the specified `info`.
    {
        info[0] = 0;
        info[1] = 0;
        info[2] = 0;
        info[3] = 0;
    }
#endif

#ifdef BSLS_PLATFORM_CPU_AVX
    /// Return the results of the `xgetbv` instruction invoked with an `xcr`
    /// value of 0.  Note that this intrinsic wrapper provides information on
    /// the features currently enabled on the processor.
    unsigned long long xgetbv0()
    {
        return _xgetbv(0);
    }
#else
    unsigned long long xgetbv0()
    {
        return 0;
    }
#endif

// ============================================================================
//                            MAIN PROGRAM
// ----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    int             test = argc > 1 ? atoi(argv[1]) : 0;
    bool         verbose = argc > 2;
    bool     veryVerbose = argc > 3;
    bool veryVeryVerbose = argc > 4;

    (void) veryVeryVerbose;

    printf("TEST " __FILE__ " CASE %d\n", test);

    if (veryVeryVerbose) {
        printFlags();
    }

    switch (test) { case 0:
      case 6: {
        // --------------------------------------------------------------------
        // TESTING NEON MACRO
        //
        // Concerns:
        // 1. The NEON-detection macro is defined to 1 only on ARM targets
        //    where NEON intrinsics can be compiled and executed.
        //
        // 2. The macro is defined when the compiler enables NEON.
        //
        // Plan:
        // 1. When NEON is detected, check the macro's value and architecture,
        //    and use NEON intrinsics to add to a vector of bytes.  (C-1)
        //
        // 2. Check compiler-provided NEON macros when NEON is not detected.
        //    (C-2)
        //
        // Testing:
        //   BSLS_PLATFORM_CPU_NEON
        // --------------------------------------------------------------------

        if (verbose) printf("\nTESTING NEON MACRO"
                            "\n==================\n");

#if defined(BSLS_PLATFORM_CPU_NEON)
        ASSERT(1 == BSLS_PLATFORM_CPU_NEON);
#if !defined(BSLS_PLATFORM_CPU_ARM)
        ASSERT(false);
#endif

        unsigned char data[8] = { 0, 1, 2, 3, 127, 128, 254, 255 };
        unsigned char result[8];
        vst1_u8(result, vadd_u8(vld1_u8(data), vdup_n_u8(1)));
        for (int i = 0; i < 8; ++i) {
            ASSERT(result[i] == static_cast<unsigned char>(data[i] + 1));
        }
#elif defined(__ARM_NEON)
        ASSERT(false);
#endif
      } break;
      case 5: {
        // --------------------------------------------------------------------
        // TESTING SSE MACROS
        //
        // Concerns:
        // 1. If an SSE-detection macro is defined, `cpuid` indicates that the
        //    associated instruction set is supported.  Note that the converse
        //    need not be true because the compiler can be configured to not
        //    emit SSE instructions even if the target supports them.
        //
        // 2. If any SSE-detection macro is defined, then either or both of
        //    the x86-family-detection macros are also defined.
        //
        // Plan:
        // 1. Use `cpuinfo` to verify macro settings.
        //
        // 2. Ensure that either the x86- or x86_64-detection macro is defined
        //    if any SSE-detection macro is defined.
        //
        // Testing
        //   BSLS_PLATFORM_CPU_SSE*
        //   BSLS_PLATFORM_CPU_AVX*
        // --------------------------------------------------------------------

        if (verbose) printf("\nTESTING SSE MACROS"
                            "\n==================\n");

        #if !defined(BSLS_PLATFORM_CPU_ARM)

        int supportedLevel;
        {
            int temp[4];
            cpuid(temp, 0);
            supportedLevel = temp[0];
        }

        int info[4] = { 0 };
        if (supportedLevel >= 0x00000001) {
            cpuid(info, 0x00000001);
        }

        #ifdef BSLS_PLATFORM_CPU_SSE
            ASSERT(1 == ((info[3] >> 25) & 0x1));
        #endif

        #ifdef BSLS_PLATFORM_CPU_SSE2
            ASSERT(1 == ((info[3] >> 26) & 0x1));
        #endif

        #ifdef BSLS_PLATFORM_CPU_SSE3
            ASSERT(1 == ((info[2] >>  0) & 0x1));
        #endif

        #ifdef BSLS_PLATFORM_CPU_SSE4_1
            ASSERT(1 == ((info[2] >> 19) & 0x1));
        #endif

        #ifdef BSLS_PLATFORM_CPU_SSE4_2
            ASSERT(1 == ((info[2] >> 20) & 0x1));
        #endif

        #if defined(BSLS_PLATFORM_CPU_SSE)    || \
            defined(BSLS_PLATFORM_CPU_SSE2)   || \
            defined(BSLS_PLATFORM_CPU_SSE3)   || \
            defined(BSLS_PLATFORM_CPU_SSE4_1) || \
            defined(BSLS_PLATFORM_CPU_SSE4_2)
            // FXSR (bit 24): XMM state saving must be supported by OS
            ASSERT(1 == ((info[3] >> 24) & 0x1));
        #endif

        #if defined(BSLS_PLATFORM_CPU_AVX) || defined(BSLS_PLATFORM_CPU_AVX2)
            // See https://stackoverflow.com/a/44157138

            // XSAVE   (bit 26): AVX state saving must be supported by CPU
            // OSXSAVE (bit 27): AVX state saving must be supported by OS
            // AVX     (bit 28): AVX instructions must be supported by CPU
            ASSERT((info[2] & 0x1c000000) == 0x1c000000);

            // AVX (bit 2): AVX state saving is enabled by the OS
            ASSERT(xgetbv0() & 0x4);
        #endif

        #ifdef BSLS_PLATFORM_CPU_AVX2
            int info7[4] = { 0 };
            if (supportedLevel >= 0x00000007) {
                cpuid(info7, 0x00000007);
            }

            // AVX2 (bit 5): AVX2 instructions must be supported by CPU
            ASSERT(1 == ((info7[1] >> 5) & 0x1));
        #endif


        #if  defined(BSLS_PLATFORM_CPU_SSE)    \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_SSE2)   \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_SSE3)   \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_SSE4_1) \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_SSE4_2) \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_AVX) \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #if  defined(BSLS_PLATFORM_CPU_AVX2) \
         && !defined(BSLS_PLATFORM_CPU_X86)    \
         && !defined(BSLS_PLATFORM_CPU_X86_64)
            ASSERT(false);
        #endif

        #else  // !ARM

        #if defined(BSLS_PLATFORM_CPU_SSE)
         || defined(BSLS_PLATFORM_CPU_SSE2)
         || defined(BSLS_PLATFORM_CPU_SSE3)
         || defined(BSLS_PLATFORM_CPU_SSE4_1)
         || defined(BSLS_PLATFORM_CPU_SSE4_2)
         || defined(BSLS_PLATFORM_CPU_AVX)
         || defined(BSLS_PLATFORM_CPU_AVX2)
            ASSERT(false);
        #endif

        #endif  // !ARM
      } break;
      case 4: {
        // --------------------------------------------------------------------
        // TESTING CONCERN: REPORT DEFINITION OF ALL PLATFORM MACROS
        //
        // Concerns:
        // 1. Audit the set of macros of concern to this component.
        //
        // Plan:
        // 1. In `verbose` mode, iterate, in alphanumerical order within themed
        //    groupings, over all macros that are either defined by this
        //    component, or are platform supplied macros of interest when
        //    defining the macros of this component.
        //
        //   1. If a macro is defined, write its name and value to the console.
        //
        //   2. If a macro is not defined, append its name to a global list of
        //      macro names that are not defined.
        //
        // 2. If in `verbose` mode, write out the list of macro names that are
        //    not defined.
        //
        // Testing
        //   CONCERN: report definition of all platform macros.
        // --------------------------------------------------------------------

        if (verbose) printf(
              "\nTESTING CONCERN: REPORT DEFINITION OF ALL PLATFORM MACROS"
              "\n=========================================================\n");

        if (!verbose) break;

        printFlags();
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // TESTING 64-BIT LITERALS
        //
        // Concerns:
        // 1. Since the actual flag indicates the lack of support for
        //    64-bit integer literals, the only way to test the flag is
        //    for the compiler to fail.  Therefore the test will check for the
        //    absence of the flag and attempt to assign 64-bit literals to a
        //    variable, ensuring the compile-time macro for support of
        //    64-bit integer literals agrees with the capability of the
        //    compiler.
        //
        // Plan:
        // 1. Assign both signed and unsigned 64-bit integer literals to
        //    variables of each type.
        //
        // 2. Verify that the compiler does not truncate the assignment or the
        //    constant by splitting the constant into 2 32-bit constants and
        //    combining them using logical operations into another
        //    64-bit value.
        //
        // 3. Verify the constructed value is equal to the 64-bit value
        //    directly assigned.
        //
        // 4. Verify no truncation is occurring by logically masking and
        //    shifting the 64-bit value with the 32-bit lo and hi words.
        //
        // Testing:
        //   BSLS_PLATFORM_NO_64_BIT_LITERALS
        // --------------------------------------------------------------------

        if (verbose) printf("\nTESTING 64-BIT LITERALS"
                            "\n=======================\n");

        if (veryVerbose) printf("64-bit integer constants supported.\n");

#ifdef BSLS_PLATFORM_OS_WINDOWS
        typedef          __int64   T;  // Int64;
        typedef unsigned __int64   U;  // Uint64;
#else
        typedef          long long T;  //Int64;
        typedef unsigned long long U;  //Uint64;
#endif

        T i, iHi, iLo, iTest;
        U u, uHi, uLo, uTest;

#if !defined(BSLS_PLATFORM_NO_64_BIT_LITERALS)
        i = 9223372036854775807LL;    // 0x7FFFFFFFFFFFFFFF
        u = 9223372036854775809ULL;   // 0x8000000000000001

        ASSERT(i == 0x7FFFFFFFFFFFFFFF);
        ASSERT(u == 0x8000000000000001);
#else
        i = 9223372036854775807LL;   // 0x7FFFFFFFFFFFFFFF
        u = 9223372036854775809uLL;  // 0x8000000000000001

        ASSERT(i == 0x7FFFFFFFFFFFFFFFLL);
        ASSERT(u == 0x8000000000000001uLL);
#endif

        // Generate test values in 32-bit parts.

        iHi   = 0x7FFFFFFF; iLo = 0xFFFFFFFF;
        iTest = iHi << 32 | iLo;
        ASSERT(               i == iTest);
        ASSERT((i & 0xFFFFFFFF) == iLo);
        ASSERT(         i >> 32 == iHi);

        uHi   = 0x80000000; uLo = 0x00000001;
        uTest = uHi << 32 | uLo;
        ASSERT(                u == uTest);
        ASSERT((u & 0x0FFFFFFFF) == uLo);
        ASSERT(          u >> 32 == uHi);

      } break;
      case 2: {
        // --------------------------------------------------------------------
        // TESTING BIG ENDIAN AND LITTLE ENDIAN
        //
        // Concerns:
        // 1. The macros BSLS_PLATFORM_IS_BIG_ENDIAN and
        //    BSLS_PLATFORM_IS_LITTLE_ENDIAN must have boolean values.
        //
        // 2. The macros BSLS_PLATFORM_IS_BIG_ENDIAN and
        //    BSLS_PLATFORM_IS_LITTLE_ENDIAN are assigned at compile time based
        //    on the platform (see overview above).  If any one of the flags or
        //    inferences is wrong, the "endian-ness" of a given platform could
        //    be wrong.  Fortunately it is possible to make run-time
        //    determination of a platform's "endian-ness" by using a union.
        //    Unfortunately such a test is more expensive than checking a flag.
        //    However, such a function is perfect for a test driver.
        //
        // Plan:
        // 1. First ensure the values for the endian macros return boolean
        //    values.  Next, ensure the compile-time macros and test functions
        //    agree with the values calculated at runtime.
        //
        // Testing:
        //   BSLS_PLATFORM_IS_LITTLE_ENDIAN
        //   BSLS_PLATFORM_IS_BIG_ENDIAN
        // --------------------------------------------------------------------

        if (verbose) printf("\nTESTING BIG ENDIAN AND LITTLE ENDIAN"
                            "\n====================================\n");

        if (veryVerbose) {
            printf("This platform is %s.\n",
                   (::isBigEndian() ? "BIG ENDIAN" : "LITTLE ENDIAN"));
        }

        // Make sure that run-time and compile-time endian-ness match.

#if defined(BSLS_PLATFORM_IS_BIG_ENDIAN)
        ASSERT(::isBigEndian()    == BSLS_PLATFORM_IS_BIG_ENDIAN);
#endif
#if defined(BSLS_PLATFORM_IS_LITTLE_ENDIAN)
        ASSERT(::isLittleEndian() ==  BSLS_PLATFORM_IS_LITTLE_ENDIAN);
#endif

      } break;
      case 1: {
        // --------------------------------------------------------------------
        // MINIMAL DEFINITION TEST
        //
        // Concerns:
        // 1. The platform is correctly detected.
        //
        // Plan:
        // 1. We want to make sure that exactly one each of OS, PROCESSOR,
        //    COMPILER and ENDIAN type is set.  We also want to make sure that
        //    at most one subtype of OS is set.  Furthermore, we want to make
        //    sure that a minor version implies a major version, and that for
        //    OS, a major version implies a subtype.  Finally, we want to make
        //    sure that one endian-ness type is defined for the platform.
        //
        // Testing:
        //   CONCERN: exactly one compiler vendor macro is defined.
        //   CONCERN: the compiler version macro is defined.
        //   CONCERN: exactly one OS type macro is defined.
        //   CONCERN: exactly one OS subtype macro is defined.
        //   CONCERN: exactly one of each CPU macro is defined.
        //   CONCERN: exactly one CPU instruction set macro is defined.
        //   CONCERN: exactly one CPU register width macro is defined.
        //   CONCERN: at most one CPU version macro is defined.
        //   CONCERN: exactly one ENDIAN macro is set.
        // --------------------------------------------------------------------

        if (verbose) printf("\nMINIMAL DEFINITION TEST"
                            "\n=======================\n");

        // Compile-time tests for this case are located in the validation
        // section of this component's header file.

        struct OsCpu {
            bsls::Platform::Os  osType;
            bsls::Platform::Cpu cpuType;
        };

        if (veryVerbose) {
            printf("\nPrint Defined Symbols\n");
            printf("\nPrint CMP-related Symbols:\n");
        }

#define MACRO_TESTEQ(X, Y)                                                   \
        ASSERT(Y == X);                                                      \
        if (veryVerbose) printf("\t%s = %d (0x%X)\n", #X, (X), (X));

#define MACRO_TESTGT(X, Y)                                                   \
        ASSERT(Y <= X);                                                      \
        if (veryVerbose) printf("\t%s = %d (0x%X)\n", #X, (X), (X));

        #if defined(BSLS_PLATFORM_CMP_CLANG)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_CLANG, 0);
        #endif
        #if defined(BSLS_PLATFORM_CMP_EDG)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_EDG, 0);
        #endif
        #if defined(BSLS_PLATFORM_CMP_GNU)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_GNU, 0);
        #endif
        #if defined(BSLS_PLATFORM_CMP_MSVC)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_MSVC, 0);
        #endif
        #if defined(BSLS_PLATFORM_CMP_SUN)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_SUN, 0);
        #endif
        #if defined(BSLS_PLATFORM_CMP_VER_MAJOR)
            MACRO_TESTGT(BSLS_PLATFORM_CMP_VER_MAJOR, 0);
        #endif

        if (veryVerbose) printf("Print OS-related Symbols:\n");

        #if defined(BSLS_PLATFORM_OS_UNIX)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_UNIX, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_CYGWIN)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_CYGWIN, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_LINUX)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_LINUX, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_FREEBSD)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_FREEBSD, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_DARWIN)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_DARWIN, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_EMSCRIPTEN)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_EMSCRIPTEN, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_SOLARIS)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_SOLARIS, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINDOWS)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINDOWS, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WIN9X)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WIN9X, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINNT)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINNT, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WIN2K)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WIN2K, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINXP)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINXP, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINS03)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINS03, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINS08)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINS08, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINVISTA)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINVISTA, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WIN7)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WIN7, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WIN8)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WIN8, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WINBLUE)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WINBLUE, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_WIN10)
            MACRO_TESTEQ(BSLS_PLATFORM_OS_WIN10, 1);
        #endif
        #if defined(BSLS_PLATFORM_OS_VER_MAJOR)
            MACRO_TESTGT(BSLS_PLATFORM_OS_VER_MAJOR, 0);
        #endif
        #if defined(BSLS_PLATFORM_OS_VER_MINOR)
            MACRO_TESTGT(BSLS_PLATFORM_OS_VER_MINOR, 0);
        #endif

        if (veryVerbose) printf("\nPrint CPU-related Symbols:\n");

        #if defined(BSLS_PLATFORM_CPU_ALPHA)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_ALPHA, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_HPPA)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_HPPA, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_X86)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_X86, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_X86_64)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_X86_64, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_IA64)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_IA64, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_MIPS)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_MIPS, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_POWERPC)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_POWERPC, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_SPARC)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_SPARC, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_WASM)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_WASM, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_32_BIT)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_32_BIT, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_64_BIT)
            MACRO_TESTEQ(BSLS_PLATFORM_CPU_64_BIT, 1);
        #endif
        #if defined(BSLS_PLATFORM_CPU_VER_MAJOR)
            MACRO_TESTGT(BSLS_PLATFORM_CPU_VER_MAJOR, 0);
        #endif

        if (veryVerbose) printf("\nPrint endian-ness symbols:\n");

        #if defined(BSLS_PLATFORM_IS_BIG_ENDIAN)
            MACRO_TESTEQ(BSLS_PLATFORM_IS_BIG_ENDIAN, 1);
        #endif
        #if defined(BSLS_PLATFORM_IS_LITTLE_ENDIAN)
            MACRO_TESTEQ(BSLS_PLATFORM_IS_LITTLE_ENDIAN, 1);
        #endif

        if (veryVerbose) printf("\nPrint inlining symbol:\n");

        if (veryVerbose) printf("\t"
                                STRINGIFY2(BSLS_PLATFORM_AGGRESSIVE_INLINE)
                                " = \""
                                STRINGIFY(BSLS_PLATFORM_AGGRESSIVE_INLINE)
                                "\"\n");

        #if defined(BSLS_PLATFORM_CMP_SUN)                                   \
            || defined(BDE_BUILD_TARGET_AGGRESSIVE_INLINE)
        ASSERT(0 == strlen(STRINGIFY(BSLS_PLATFORM_AGGRESSIVE_INLINE)));
        #else
        ASSERT(0 == strcmp(STRINGIFY(BSLS_PLATFORM_AGGRESSIVE_INLINE),
                                     "inline"));
        #endif

        // Clean up locally scoped macros
#undef MACRO_TESTEQ
#undef MACRO_TESTGT
      } break;
      default: {
        fprintf( stderr, "WARNING: CASE `%d` NOT FOUND.\n" , test);
        testStatus = -1;
      }
    }

    if (testStatus > 0) {
        printFlags();
        fprintf( stderr, "Error, non-zero test status = %d.\n", testStatus );
    }
    return testStatus;
}

// ----------------------------------------------------------------------------
// Copyright 2019 Bloomberg Finance L.P.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
// ----------------------------- END-OF-FILE ----------------------------------
