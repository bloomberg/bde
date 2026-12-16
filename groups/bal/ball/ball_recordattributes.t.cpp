// ball_recordattributes.t.cpp                                        -*-C++-*-
#include <ball_recordattributes.h>

#include <bslim_testutil.h>

#include <bdlma_bufferedsequentialallocator.h>

#include <bdlsb_fixedmemoutstreambuf.h>

#include <bdlt_datetimeutil.h>
#include <bdlt_epochutil.h>

#include <bslma_defaultallocatorguard.h>
#include <bslma_testallocator.h>
#include <bslma_testallocatorexception.h>
#include <bslma_testallocatormonitor.h>

#include <bslmf_assert.h>

#include <bsls_assert.h>
#include <bsls_asserttest.h>
#include <bsls_platform.h>
#include <bsls_types.h>

#include <bsl_cstddef.h>
#include <bsl_cstdlib.h>      // atoi()
#include <bsl_cstring.h>      // strlen(), memset(), memcpy(), memcmp()
#include <bsl_iostream.h>
#include <bsl_iomanip.h>
#include <bsl_locale.h>
#include <bsl_new.h>          // placement `new` syntax
#include <bsl_sstream.h>

#ifdef BSLS_PLATFORM_OS_UNIX
#include <unistd.h>           // getpid()
#endif

using namespace BloombergLP;
using namespace bsl;

//=============================================================================
//                             TEST PLAN
//-----------------------------------------------------------------------------
//                              Overview
//                              --------
// This test plan follows the standard approach for Attribute Classes.
// There are five main areas under test:
//
// 1. *Basic Value Semantics*
//    This tests all constructors and basic manipulators (setters and getters)
//    to make sure they work as expected.  No constraints or object or class
//    invariants are known, so none are tested.
//
// 2. *Streaming*
//    This tests streamIn/streamOut functionality to ensure that
//    `ball::RecordAttributes` objects behave correctly in normal streaming
//    and in presence of stream exceptions.
//
//    When a streaming exception occurs, we guarantee internal consistency,
//    but not specific value.  The test suite verifies object consistency
//    simply by allowing the object destructor to work correctly.
//
// 3. `setMessage`, `clearMessage`
//    This tests `setMessage` and `clearMessage`, and, in particular, their
//    interaction with the `messageStream` and `messageStreamBuf` accessors.
//
// 4. `reset`
//    This tests resetting all attributes to their defaults, memory reuse, and
//    the interaction with the cached message stream.
//
// 5. *Usage Test*
//    This illustrates simple usage examples, taken from the component
//    header file.
//-----------------------------------------------------------------------------
// `ball::RecordAttributes` public interface:
// [ 2] ball::RecordAttributes(bslma::Allocator *ba = 0);
// [ 3] ball::RecordAttributes(ts, pid, tid, fn, ln, cat, sev, msg, *ba);
// [ 2] ball::RecordAttributes(const ball::RecordAttributes& orig, *ba);
// [ 2] ~ball::RecordAttributes();
// [ 2] ball::RecordAttributes& operator=(const ball::RecordAttributes&);
// [ 7] void reset();
// [ 2] void setCategory(const char *category);
// [ 2] void setFileName(const char *fileName);
// [ 2] void setLineNumber(int lineNumber);
// [ 4] void setMessage(const char *message);
// [ 2] void setProcessID(int processID);
// [ 2] void setSeverity(int severity);
// [ 2] void setThreadID(bsls::Types::Uint64 threadID);
// [ 2] void setTimestamp(const bdlt::Datetime& timestamp);
// [ 2] const char *category() const;
// [ 2] const char *fileName() const;
// [ 2] int lineNumber() const;
// [ 2] const char *message() const;
// [ 2] bslstl::StringRef messageRef() const;
// [ 2] int processID() const;
// [ 2] int severity() const;
// [ 2] bsls::Types::Uint64 threadID() const;
// [ 2] const bdlt::Datetime& timestamp() const;
// [ 4] void clearMessage();
// [ 2] bdlsb::MemOutStreamBuf& messageStreamBuf();
// [ 2] bsl::ostream& messageStream();
// [ 2] ostream& print(ostream& os, int level = 0, int spl = 4) const;
//
// [ 2] bool operator==(const Obj& lhs, const Obj& rhs);
// [ 2] bool operator!=(const Obj& lhs, const Obj& rhs);
// [ 2] ostream& operator<<(ostream& os, const ball::RecordAttributes&);
//-----------------------------------------------------------------------------
// [ 1] BREATHING TEST
// [ 5] USAGE EXAMPLE 1
// [ 6] USAGE EXAMPLE 2

// ============================================================================
//                     STANDARD BDE ASSERT TEST FUNCTION
// ----------------------------------------------------------------------------

namespace {

int testStatus = 0;

void aSsErT(bool condition, const char *message, int line)
{
    if (condition) {
        cout << "Error " __FILE__ "(" << line << "): " << message
             << "    (failed)" << endl;

        if (0 <= testStatus && testStatus <= 100) {
            ++testStatus;
        }
    }
}

}  // close unnamed namespace

// ============================================================================
//               STANDARD BDE TEST DRIVER MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT       BSLIM_TESTUTIL_ASSERT
#define ASSERTV      BSLIM_TESTUTIL_ASSERTV

#define LOOP_ASSERT  BSLIM_TESTUTIL_LOOP_ASSERT
#define LOOP0_ASSERT BSLIM_TESTUTIL_LOOP0_ASSERT
#define LOOP1_ASSERT BSLIM_TESTUTIL_LOOP1_ASSERT
#define LOOP2_ASSERT BSLIM_TESTUTIL_LOOP2_ASSERT
#define LOOP3_ASSERT BSLIM_TESTUTIL_LOOP3_ASSERT
#define LOOP4_ASSERT BSLIM_TESTUTIL_LOOP4_ASSERT
#define LOOP5_ASSERT BSLIM_TESTUTIL_LOOP5_ASSERT
#define LOOP6_ASSERT BSLIM_TESTUTIL_LOOP6_ASSERT

#define Q            BSLIM_TESTUTIL_Q   // Quote identifier literally.
#define P            BSLIM_TESTUTIL_P   // Print identifier and value.
#define P_           BSLIM_TESTUTIL_P_  // P(X) without '\n'.
#define T_           BSLIM_TESTUTIL_T_  // Print a tab (w/o newline).
#define L_           BSLIM_TESTUTIL_L_  // current Line number

// ============================================================================
//                  NEGATIVE-TEST MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT_SAFE_PASS(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_PASS(EXPR)
#define ASSERT_SAFE_FAIL(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_FAIL(EXPR)
#define ASSERT_PASS(EXPR)      BSLS_ASSERTTEST_ASSERT_PASS(EXPR)
#define ASSERT_FAIL(EXPR)      BSLS_ASSERTTEST_ASSERT_FAIL(EXPR)
#define ASSERT_OPT_PASS(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_PASS(EXPR)
#define ASSERT_OPT_FAIL(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_FAIL(EXPR)

//=============================================================================
//                  GLOBAL TYPEDEFS/CONSTANTS FOR TESTING
//-----------------------------------------------------------------------------

typedef ball::RecordAttributes Obj;
typedef bsls::Types::IntPtr    IntPtr;

struct my_RecordAttributes {
    bdlt::Datetime       timestamp;
    int                  processID;
    bsls::Types::Uint64  threadID;
    const char          *fileName;
    int                  lineNumber;
    const char          *category;
    int                  severity;
    const char          *message;
};

struct my_TestMessage {
    const char *msg;
    int         len1;
    int         len2;
};

my_TestMessage testMsgs[] = {
    {"",              0,  0},
    {"\0",            0,  0},
    {"a",             1,  1},
    {"a\0",           1,  1},
    {"ab",            2,  2},
    {"ab\0",          2,  2},
    {"abc",           3,  3},
    {"abc\0",         3,  3},
    {"abc\0d",        3,  5},
    {"abc\0de",       3,  6},
    {"abc\0def",      3,  7},
    {"abc\0def\0",    3,  7},
    {"abc\0def\0g",   3,  9},
    {"abc\0def\0gh",  3, 10},
    {"abc\0def\0ghi", 3, 11},
};

enum { NUM_TEST_MSGS = sizeof(testMsgs) / sizeof(testMsgs[0]) };

static const bsl::string PALATE_CLEANSER1 = "lime sorbet";
static const bsl::string PALATE_CLEANSER2 = "coffee grounds";

const bsl::ostringstream REF_STREAM;

// ============================================================================
//                                 TYPE TRAITS
// ----------------------------------------------------------------------------

BSLMF_ASSERT(true == bslma::UsesBslmaAllocator<Obj>::value);

//=============================================================================
//                             USAGE EXAMPLE 2
//-----------------------------------------------------------------------------
class Information
{
  private:
    bsl::string d_heading;
    bsl::string d_contents;

  public:
    Information(const char *heading, const char *contents);
    const bsl::string& heading() const;
    const bsl::string& contents() const;
};

Information::Information(const char *heading, const char *contents)
: d_heading(heading)
, d_contents(contents)
{
}

const bsl::string& Information::heading() const
{
    return d_heading;
}

const bsl::string& Information::contents() const
{
    return d_contents;
}

bsl::ostream& operator<<(bsl::ostream& stream, const Information& information)
{
    stream << information.heading() << endl;
    stream << '\t';
    stream << information.contents() << endl;
    return stream;
}

void streamInformationIntoMessageAttribute(ball::RecordAttributes& attributes,
                                           const Information&      information)
{
    attributes.clearMessage();
    bsl::ostream os(&attributes.messageStreamBuf());
    os << information;
}
//=============================================================================
//                             USAGE EXAMPLE 1
//-----------------------------------------------------------------------------

void printMessage(ostream& stream, const ball::RecordAttributes& attributes)
{
using namespace bsl;  // automatically added by script

    stream << "\tTimestamp: " << attributes.timestamp()  << endl;
    stream << "\tCategory:  " << attributes.category( )  << endl;
    stream << "\tMessage:   " << attributes.messageRef() << endl;
    stream << endl;
}

//=============================================================================
//                  GLOBAL HELPER FUNCTIONS FOR TESTING
//-----------------------------------------------------------------------------

void countImbueEvents(bsl::ios_base::event event,
                     bsl::ios_base&      stream,
                     int                 index)
{
    if (bsl::ios_base::imbue_event == event) {
        ++stream.iword(index);
    }
}

void initRecordAttributes(ball::RecordAttributes&    lhs,
                          const my_RecordAttributes& rhs)
{
    lhs.setTimestamp(rhs.timestamp);
    lhs.setProcessID(rhs.processID);
    lhs.setThreadID(rhs.threadID);
    lhs.setFileName(rhs.fileName);
    lhs.setLineNumber(rhs.lineNumber);
    lhs.setCategory(rhs.category);
    lhs.setSeverity(rhs.severity);
    lhs.setMessage(rhs.message);

    ASSERT(0 == strcmp(lhs.category(), rhs.category));
    ASSERT(0 == strcmp(lhs.fileName(), rhs.fileName));
    ASSERT(0 == strcmp(lhs.message(),  rhs.message));
    ASSERT(lhs.lineNumber() == rhs.lineNumber);
    ASSERT(lhs.processID()  == rhs.processID);
    ASSERT(lhs.severity()   == rhs.severity);
    ASSERT(lhs.threadID()   == rhs.threadID);
    ASSERT(lhs.timestamp()  == rhs.timestamp);
}

#define EXPLICIT_CONSTRUCTOR(OBJ, ORA, ALLOC)                       \
    Obj OBJ(ORA.timestamp,                                          \
            ORA.processID,                                          \
            ORA.threadID,                                           \
            ORA.fileName,                                           \
            ORA.lineNumber,                                         \
            ORA.category,                                           \
            ORA.severity,                                           \
            ORA.message,                                            \
            ALLOC);                                                 \
    ASSERT(0 == strcmp(OBJ.category(), ORA.category));              \
    ASSERT(0 == strcmp(OBJ.fileName(), ORA.fileName));              \
    ASSERT(0 == strcmp(OBJ.message(),  ORA.message));               \
    ASSERT(OBJ.lineNumber() == ORA.lineNumber);                     \
    ASSERT(OBJ.processID()  == ORA.processID);                      \
    ASSERT(OBJ.severity()   == ORA.severity);                       \
    ASSERT(OBJ.threadID()   == ORA.threadID);                       \
    ASSERT(OBJ.timestamp()  == ORA.timestamp);

//=============================================================================
//                              MAIN PROGRAM
//-----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    int  test            = argc > 1 ? atoi(argv[1]) : 0;
    bool verbose         = argc > 2;
    bool veryVerbose     = argc > 3;
    bool veryVeryVerbose = argc > 4;

    cout << "TEST " << __FILE__ << " CASE " << test << endl;

    bslma::TestAllocator testAllocator(veryVeryVerbose);

    switch (test) { case 0:  // Zero is always the leading case.
      case 7: {
        // --------------------------------------------------------------------
        // TESTING `reset`
        //
        // Concerns:
        // 1. All attributes, including the timestamp, kernel thread ID, and
        //    message, are reset to their default values.
        //
        // 2. Resetting a default or previously reset object has no effect on
        //    its value.
        //
        // 3. Reset does not allocate memory, retains storage for the filename
        //    and category, and does not change the object's allocator.
        //
        // 4. The message buffer is reset as if `clearMessage` had been called,
        //    and both message streaming interfaces remain usable.
        //
        // 5. The cached stream state is reset except for the locale, installed
        //    callbacks, and pword/iword data, which are preserved.
        //
        // Plan:
        // 1. For objects using default and supplied allocators, populate every
        //    attribute, varying string lengths and including embedded nulls.
        //    Reset default, populated, and previously reset objects, comparing
        //    each to a default object.  Use allocator monitors to verify that
        //    reset does not allocate.  (C-1..3)
        //
        // 2. Repopulate filename and category to verify storage reuse, then
        //    force growth with a different default allocator installed to
        //    verify that the original allocator is still used.  Verify that
        //    all memory is released on destruction.  (C-3)
        //
        // 3. Compare message buffer capacity after reset with that of an
        //    equivalent object after `clearMessage`.  (C-4)
        //
        // 4. Modify every part of the cached stream state before reset.  Check
        //    its state afterward, then stream a new message through each
        //    streaming interface, resetting in between.  (C-4,5)
        //
        // Testing:
        //   void reset();
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "TESTING `reset`" << endl
                                  << "===============" << endl;

        static const struct {
            int d_line;
            int d_length;
        } DATA[] = {
            // LINE  LENGTH
            // ----  ------
            { L_,       0 },
            { L_,       1 },
            { L_,      31 },
            { L_,      32 },
            { L_,     255 },
            { L_,     256 },
            { L_,     257 },
            { L_,    4096 }
        };
        const int NUM_DATA = sizeof DATA / sizeof *DATA;

        bslma::TestAllocator scratch("scratch", veryVeryVerbose);
        const Obj            DEFAULT(&scratch);

        for (int ti = 0; ti < NUM_DATA; ++ti) {
            const int LINE   = DATA[ti].d_line;
            const int LENGTH = DATA[ti].d_length;

            bsl::string text(LENGTH, 'x', &scratch);
            if (1 < LENGTH) {
                text[LENGTH / 2] = '\0';
            }
            const bsl::string longer(4 * LENGTH + 1024, 'y', &scratch);

            Obj mY(&scratch);
            mY.setMessage(text);
            mY.clearMessage();
            const bsl::size_t CAPACITY = mY.messageStreamBuf().capacity();

            for (int cfg = 0; cfg < 2; ++cfg) {
                bslma::TestAllocator da("default", veryVeryVerbose);
                bslma::TestAllocator oa("object", veryVeryVerbose);
                bslma::TestAllocator na("new default", veryVeryVerbose);
                bslma::DefaultAllocatorGuard dag(&da);

                bslma::TestAllocator& objAllocator = cfg ? oa : da;
                bslma::TestAllocator& nonAllocator = cfg ? da : oa;

                {
                    Obj        mX(cfg ? &oa : 0);
                    const Obj& X = mX;

                    bslma::DefaultAllocatorGuard nag(&na);

                    {
                        bslma::TestAllocatorMonitor oam(&objAllocator);
                        mX.reset();
                        ASSERTV(LINE, cfg, DEFAULT == X);
                        ASSERTV(LINE, cfg, oam.isTotalSame());
                    }

                    const bsls::Types::Uint64 MAX_ID =
                                          ~static_cast<bsls::Types::Uint64>(0);
                    mX.setTimestamp(bdlt::Datetime(2026, 12, 11, 12, 34, 56));
                    mX.setProcessID(1234);
                    mX.setThreadID(MAX_ID);
                    mX.setKernelThreadID(MAX_ID - 1);
                    mX.setFileName(text);
                    mX.setLineNumber(5678);
                    mX.setCategory(text);
                    mX.setSeverity(192);
                    mX.setMessage(text);
                    ASSERTV(LINE, cfg, DEFAULT != X);

                    for (int repeat = 0; repeat < 2; ++repeat) {
                        bslma::TestAllocatorMonitor oam(&objAllocator);

                        mX.reset();

                        ASSERTV(LINE, cfg, repeat, DEFAULT == X);
                        ASSERTV(LINE, cfg, repeat, 0 == X.kernelThreadID());
                        ASSERTV(LINE, cfg, repeat, oam.isTotalSame());
                        ASSERTV(LINE,
                                cfg,
                                repeat,
                                CAPACITY == mX.messageStreamBuf().capacity());
                    }

                    {
                        bslma::TestAllocatorMonitor oam(&objAllocator);
                        mX.setFileName(text);
                        mX.setCategory(text);
                        ASSERTV(LINE, cfg, oam.isTotalSame());
                    }

                    {
                        bslma::TestAllocatorMonitor oam(&objAllocator);
                        mX.setFileName(longer);
                        mX.setCategory(longer);
                        mX.setMessage(longer);
                        ASSERTV(LINE, cfg, oam.isTotalUp());
                    }
                }

                ASSERTV(LINE, cfg, 0 == nonAllocator.numBlocksTotal());
                ASSERTV(LINE, cfg, 0 == na.numBlocksTotal());
                ASSERTV(LINE, cfg, 0 == da.numBlocksInUse());
                ASSERTV(LINE, cfg, 0 == oa.numBlocksInUse());
            }
        }

        if (veryVerbose) cout << "Test cached stream state." << endl;

        bslma::TestAllocator         oa("object", veryVeryVerbose);
        bslma::TestAllocator         da("default", veryVeryVerbose);
        bslma::DefaultAllocatorGuard dag(&da);
        {
            const bsl::locale locale(bsl::locale::classic(),
                                    new bsl::numpunct<char>());
            const int         INDEX = bsl::ios_base::xalloc();
            int               token = 0;
            Obj               mX(&oa);
            const Obj&        X = mX;

            mX.setMessage("old message");
            bsl::ostream&           stream = mX.messageStream();
            bdlsb::MemOutStreamBuf *buffer = &mX.messageStreamBuf();

            stream.imbue(locale);
            stream.iword(INDEX) = 41;
            stream.pword(INDEX) = &token;
            stream.register_callback(&countImbueEvents, INDEX);
            stream << bsl::hex << bsl::setw(9) << bsl::setprecision(2)
                   << bsl::setfill('*');
            stream.tie(&bsl::cout);
            stream.exceptions(bsl::ios_base::eofbit);
            stream.setstate(bsl::ios_base::failbit | bsl::ios_base::badbit);

            bslma::TestAllocatorMonitor oam(&oa);
            bslma::TestAllocatorMonitor dam(&da);

            mX.reset();

            ASSERT(DEFAULT == X);
            ASSERT(oam.isTotalSame());
            ASSERT(dam.isTotalSame());
            ASSERT(&stream == &mX.messageStream());
            ASSERT(buffer == &mX.messageStreamBuf());
            ASSERT(buffer == stream.rdbuf());
            ASSERT(REF_STREAM.flags() == stream.flags());
            ASSERT(REF_STREAM.width() == stream.width());
            ASSERT(REF_STREAM.fill() == stream.fill());
            ASSERT(REF_STREAM.precision() == stream.precision());
            ASSERT(REF_STREAM.rdstate() == stream.rdstate());
            ASSERT(REF_STREAM.exceptions() == stream.exceptions());
            ASSERT(REF_STREAM.tie() == stream.tie());
            ASSERT(locale == stream.getloc());
            ASSERT(41 == stream.iword(INDEX));
            ASSERT(&token == stream.pword(INDEX));

            stream.imbue(bsl::locale::classic());
            ASSERT(42 == stream.iword(INDEX));

            mX.messageStream() << 123;
            ASSERT("123" == X.messageRef());

            mX.reset();
            bsl::ostream output(&mX.messageStreamBuf());
            output << 456;
            ASSERT("456" == X.messageRef());
        }
        ASSERT(0 == oa.numBlocksInUse());
        ASSERT(0 == da.numBlocksInUse());
      } break;

      case 6: {
        // --------------------------------------------------------------------
        // TESTING USAGE EXAMPLE 2
        //
        // Concerns:
        //   The usage example-2 provided in the component header file must
        //   compile, link, and run on all platforms as shown.
        //
        // Plan:
        //   Incorporate usage example-2 from header into driver, remove
        //   leading comment characters, and replace `assert` with `ASSERT`.
        //
        // Testing:
        //   USAGE EXAMPLE 2
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "Testing Usage Example-2" << endl
                                  << "=======================" << endl;

        Information info("MY-HEADING", "MY-CONTENTS");
        ball::RecordAttributes attr;
        streamInformationIntoMessageAttribute(attr, info);
        if (verbose) {
            cout << attr.message();
        }

      } break;

      case 5: {
        // --------------------------------------------------------------------
        // TESTING USAGE EXAMPLE 1
        //
        // Concerns:
        //   The usage example-1 provided in the component header file must
        //   compile, link, and run on all platforms as shown.
        //
        // Plan:
        //   Incorporate usage example-1 from header into driver, remove
        //   leading comment characters, and replace `assert` with `ASSERT`.
        //
        // Testing:
        //   USAGE EXAMPLE 1
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "Testing Usage Example-1" << endl
                                  << "=======================" << endl;

        {
            char buf[2048];
            bdlsb::FixedMemOutStreamBuf obuf(buf, sizeof buf);
            bsl::ostream out(&obuf);

            enum Severity { INFO, WARN, BUY, SELL };
            const char *Category[] = { "Bonds", "Equities", "Futures" };

            ball::RecordAttributes attributes;
            bdlt::Datetime now = bdlt::EpochUtil::convertFromTimeT(time(0));
            attributes.setTimestamp(now);
            #ifdef BSLS_PLATFORM_OS_UNIX
            attributes.setProcessID(getpid());
            #endif
            attributes.setThreadID(-1);        // pthread_self()
            attributes.setFileName(__FILE__);
            attributes.setLineNumber(__LINE__);
            attributes.setCategory(Category[2]);
            attributes.setSeverity(WARN);
            attributes.setMessage(
                                 "sugar up (locust infestations on the rise)");

            if (veryVerbose) { cout << attributes << endl; }

            printMessage(out, attributes);
            if (veryVerbose) { out << ends; cout << buf << endl; }
        }
      } break;

      case 4: {
        // --------------------------------------------------------------------
        // TESTING `setMessage`, `clearMessage` METHODS
        //
        // Concerns:
        // 1. Calling `setMessage` results in the message being set to the
        //    expected value.
        //
        // 2. Calling `clearMessage` results in the message being cleared.
        //
        // 3. Streaming into the message following a call to `setMessage` or
        //    `clearMessage` extends the clobbered message.
        //
        // 4. Stream state is reset when clobbering the message via a call to
        //    `setMessage` or `clearMessage`.
        //
        // Plan:
        // 1. Set the message to a series of test messages, in isolation then
        //    in series, verifying at each step.
        //
        // 2. Starting from a series of different test messages, verify that
        //    clearing the message works.
        //
        // 3. Using a table of sample messages, test starting with each of
        //    them, then clobbering with a palate cleanser, followed by
        //    streaming in another message from the table.  Manipulate the
        //    stream state before clobbering, then assert that it's reset
        //    afterwards.
        //
        // Testing:
        //   void setMessage(const char *message);
        //   void clearMessage();
        // --------------------------------------------------------------------

        if (verbose) cout << endl
                          << "`setMessage`, `clearMessage` METHODS" << endl
                          << "====================================" << endl;

        if (veryVerbose) cout << "Test `setMessage`." << endl;

        for (int i = 0; i < NUM_TEST_MSGS; ++i) {
            Obj mX;
            ASSERT(mX.messageRef() == "");
            mX.setMessage(testMsgs[i].msg);
            LOOP_ASSERT(i, mX.messageRef() == testMsgs[i].msg);
        }
        {
            Obj mX;
            for (int i = 0; i < NUM_TEST_MSGS; ++i) {
                mX.setMessage(testMsgs[i].msg);
                LOOP_ASSERT(i, mX.messageRef() == testMsgs[i].msg);
            }
        }

        if (veryVerbose) cout << "Test `clearMessage`." << endl;

        for (int i = 0; i < NUM_TEST_MSGS; ++i) {
            Obj mX;
            mX.clearMessage();
            LOOP_ASSERT(i, mX.messageRef() == "");
            mX.setMessage(testMsgs[i].msg);
            mX.clearMessage();
            LOOP_ASSERT(i, mX.messageRef() == "");
        }
        {
            Obj mX;
            for (int i = 0; i < NUM_TEST_MSGS; ++i) {
                mX.setMessage(testMsgs[i].msg);
                LOOP_ASSERT(i, mX.messageRef() == testMsgs[i].msg);
                mX.clearMessage();
                LOOP_ASSERT(i, mX.messageRef() == "");
            }
        }

        if (veryVerbose) cout << "Test interaction between message clobbering "
                                 "and streaming." << endl;

        for (int i = 0; i != NUM_TEST_MSGS; ++i) {
            for (int j = 0; j != NUM_TEST_MSGS; ++j) {
                {
                    // setMessage
                    Obj mX;
                    mX.messageStream() << testMsgs[i].msg;
                    LOOP2_ASSERT(i, j, mX.messageRef() == testMsgs[i].msg);

                    mX.setMessage(PALATE_CLEANSER1.c_str());
                    LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER1);

                    mX.messageStream() << testMsgs[j].msg;
                    LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER1 +
                                                              testMsgs[j].msg);

                    mX.messageStream()
                        << bsl::hex
                        << bsl::setw(1)
                        << bsl::setprecision(1)
                        << bsl::setfill('*');
                    mX.messageStream().exceptions(std::ios_base::failbit);
                    mX.messageStream().tie(&bsl::cout);

                    mX.setMessage(PALATE_CLEANSER2.c_str());
                    LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER2);
                    LOOP2_ASSERT(i, j, mX.messageStream().flags() ==
                                                           REF_STREAM.flags());
                    LOOP2_ASSERT(i, j, mX.messageStream().width() ==
                                                           REF_STREAM.width());
                    LOOP2_ASSERT(i, j, mX.messageStream().fill() ==
                                                           REF_STREAM.fill());
                    LOOP2_ASSERT(i, j, mX.messageStream().precision() ==
                                                       REF_STREAM.precision());
                    LOOP2_ASSERT(i, j, mX.messageStream().rdstate() ==
                                                         REF_STREAM.rdstate());
                    LOOP2_ASSERT(i, j, mX.messageStream().exceptions() ==
                                                      REF_STREAM.exceptions());
                    LOOP2_ASSERT(i, j, mX.messageStream().tie() ==
                                                             REF_STREAM.tie());

                    {
                        bsl::ostream ostr(&mX.messageStreamBuf());
                        ostr << testMsgs[j].msg;
                    }
                    LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER2 +
                                                              testMsgs[j].msg);
                }
                {
                    // clearMessage
                    Obj mX;
                    mX.messageStream() << testMsgs[i].msg;
                    LOOP2_ASSERT(i, j, mX.messageRef() == testMsgs[i].msg);

                    mX.messageStream().setstate(bsl::ios_base::failbit);
                    LOOP2_ASSERT(i, j, !mX.messageStream());

                    mX.clearMessage();
                    LOOP2_ASSERT(i, j, mX.messageRef() == "");
                    LOOP2_ASSERT(i, j, !!mX.messageStream());

                    mX.messageStream() << testMsgs[j].msg;

                    mX.messageStream()
                        << bsl::hex
                        << bsl::setw(1)
                        << bsl::setprecision(1)
                        << bsl::setfill('*');
                    mX.messageStream().exceptions(std::ios_base::failbit);
                    mX.messageStream().tie(&bsl::cout);

                    LOOP2_ASSERT(i, j, mX.messageRef() == testMsgs[j].msg);

                    mX.clearMessage();
                    LOOP2_ASSERT(i, j, mX.messageRef() == "");
                    LOOP2_ASSERT(i, j, mX.messageStream().flags() ==
                                                           REF_STREAM.flags());
                    LOOP2_ASSERT(i, j, mX.messageStream().width() ==
                                                           REF_STREAM.width());
                    LOOP2_ASSERT(i, j, mX.messageStream().fill() ==
                                                           REF_STREAM.fill());
                    LOOP2_ASSERT(i, j, mX.messageStream().precision() ==
                                                       REF_STREAM.precision());
                    LOOP2_ASSERT(i, j, mX.messageStream().rdstate() ==
                                                         REF_STREAM.rdstate());
                    LOOP2_ASSERT(i, j, mX.messageStream().exceptions() ==
                                                      REF_STREAM.exceptions());
                    LOOP2_ASSERT(i, j, mX.messageStream().tie() ==
                                                             REF_STREAM.tie());
                    {
                        bsl::ostream ostr(&mX.messageStreamBuf());
                        ostr << testMsgs[j].msg;
                    }
                    LOOP2_ASSERT(i, j, mX.messageRef() == testMsgs[j].msg);
                }
            }
        }
      } break;

      case 3: {
        // --------------------------------------------------------------------
        // Initialization Constructor Test
        //
        // Testing:
        //   ball::RecordAttributes(ts, pid, tid, fn, ln, cat, sev, msg, *ba);
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "Initialization Constructor Test" << endl
                                  << "===============================" << endl;

        const char           *DEFAULT_CATEGORY       = "";
        const char           *DEFAULT_FILENAME       = "";
        const int             DEFAULT_LINENUMBER     = 0;
        const char           *DEFAULT_MESSAGE        = "";
        const int             DEFAULT_PROCESSID      = 0;
        const int             DEFAULT_SEVERITY       = 0;
        const int             DEFAULT_THREADID       = 0;
        const int             DEFAULT_KERNELTHREADID = 0;
        const bdlt::Datetime  DEFAULT_TIMESTAMP;

        const char     *OTHER_CATEGORY       = "category";
        const char     *OTHER_FILENAME       = "filename.cpp";
        const int       OTHER_LINENUMBER     = L_;
        const char     *OTHER_MESSAGE        = "message";
        const int       OTHER_PROCESSID      = 13248;
        const int       OTHER_SEVERITY       = 128;
        const int       OTHER_THREADID       = 19;
        const int       OTHER_KERNELTHREADID = 23;
        bdlt::Datetime  OTHER_TIMESTAMP =
                            bdlt::EpochUtil::convertFromTimeT(time(0));  // now

        {
            Obj mX;  const Obj& X = mX;

            Obj mY(DEFAULT_TIMESTAMP,
                   DEFAULT_PROCESSID,
                   DEFAULT_THREADID,
                   DEFAULT_KERNELTHREADID,
                   DEFAULT_FILENAME,
                   DEFAULT_LINENUMBER,
                   DEFAULT_CATEGORY,
                   DEFAULT_SEVERITY,
                   DEFAULT_MESSAGE);
            const Obj& Y = mY;
            if (veryVeryVerbose) { T_ P(X);  T_ P(Y); }

            ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
            ASSERT(1 == (X == Y));          ASSERT(0 == (X != Y));
        }

        {
            Obj mX;  const Obj& X = mX;
            mX.setCategory(OTHER_CATEGORY);
            mX.setFileName(OTHER_FILENAME);
            mX.setLineNumber(OTHER_LINENUMBER);
            mX.setMessage(OTHER_MESSAGE);
            mX.setProcessID(OTHER_PROCESSID);
            mX.setSeverity(OTHER_SEVERITY);
            mX.setThreadID(OTHER_THREADID);
            mX.setKernelThreadID(OTHER_KERNELTHREADID);
            mX.setTimestamp(OTHER_TIMESTAMP);

            Obj mY(OTHER_TIMESTAMP,
                   OTHER_PROCESSID,
                   OTHER_THREADID,
                   OTHER_KERNELTHREADID,
                   OTHER_FILENAME,
                   OTHER_LINENUMBER,
                   OTHER_CATEGORY,
                   OTHER_SEVERITY,
                   OTHER_MESSAGE);
            const Obj& Y = mY;
            if (veryVeryVerbose) { T_ P(X);  T_ P(Y); }

            ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
            ASSERT(1 == (X == Y));          ASSERT(0 == (X != Y));
        }

        if (veryVerbose) cout << "Test that the internal memory management "
                                 "system is hooked up properly." << endl;
        {
            char memory[2048];
            bdlma::BufferedSequentialAllocator a(memory, sizeof memory);

            new(a.allocate(sizeof(Obj)))
              Obj(DEFAULT_TIMESTAMP,
                  DEFAULT_PROCESSID,
                  DEFAULT_THREADID,
                  DEFAULT_KERNELTHREADID,
                  "a_string_long_enough_to_trigger_allocation",
                  DEFAULT_LINENUMBER,
                  "a_string_long_enough_to_trigger_allocation",
                  DEFAULT_SEVERITY,
                  "a_string_long_enough_to_trigger_allocation",
                  &a);

            // No destructor is called; will produce memory leak in purify
            // if internal allocators are not hooked up properly.
        }
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // Basic Attribute Test
        //
        // Testing:
        //   ball::RecordAttributes(bslma::Allocator *ba = 0);
        //   ball::RecordAttributes(const ball::RecordAttributes& orig, *ba);
        //   ~ball::RecordAttributes();
        //   ball::RecordAttributes& operator=(const ball::RecordAttributes&);
        //   void setCategory(const char *category);
        //   void setFileName(const char *fileName);
        //   void setLineNumber(int lineNumber);
        //   void setMessage(const char *message);
        //   void setProcessID(int processID);
        //   void setSeverity(int severity);
        //   void setThreadID(bsls::Types::Uint64 threadID);
        //   void setTimestamp(const bdlt::Datetime& timestamp);
        //   const char *category() const;
        //   const char *fileName() const;
        //   int lineNumber() const;
        //   const char *message() const;
        //   bslstl::StringRef messageRef() const;
        //   int processID() const;
        //   int severity() const;
        //   bsls::Types::Uint64 threadID() const;
        //   const bdlt::Datetime& timestamp() const;
        //   void clearMessage();
        //   bdlsb::MemOutStreamBuf& messageStreamBuf();
        //   bsl::ostream& messageStream();
        //   ostream& print(ostream& os, int level = 0, int spl = 4) const;
        //   bool operator==(const Obj& lhs, const Obj& rhs);
        //   bool operator!=(const Obj& lhs, const Obj& rhs);
        //   ostream& operator<<(ostream& os, const ball::RecordAttributes&);
        //
        //   Note: '^' indicates a private method which is tested indirectly.
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "Basic Attribute Test" << endl
                                  << "====================" << endl;

        const char           *DEFAULT_CATEGORY   = "";
        const char           *DEFAULT_FILENAME   = "";
        const int             DEFAULT_LINENUMBER = 0;
        const char           *DEFAULT_MESSAGE    = "";
        const int             DEFAULT_PROCESSID  = 0;
        const int             DEFAULT_SEVERITY   = 0;
        const int             DEFAULT_THREADID   = 0;
        const bdlt::Datetime  DEFAULT_TIMESTAMP;

        const char     *OTHER_CATEGORY   = "category";
        const char     *OTHER_FILENAME   = "filename.cpp";
        const int       OTHER_LINENUMBER = L_;
        const char     *OTHER_MESSAGE    = "message";
        const int       OTHER_PROCESSID  = 13248;
        const int       OTHER_SEVERITY   = 128;
        const int       OTHER_THREADID   = 19;
        bdlt::Datetime  OTHER_TIMESTAMP  =
                            bdlt::EpochUtil::convertFromTimeT(time(0));  // now

        Obj mX;  const Obj& X = mX;
        Obj mY;  const Obj& Y = mY;
        Obj mZ;  const Obj& Z = mZ;  // Z is the control
        if (veryVeryVerbose) { P_(X); P_(Y); P(Z); }

        if (veryVerbose) cout << "\n Check default ctor." << endl;

        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Z == Y));          ASSERT(0 == (Z != Y));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        if (veryVerbose)
            cout << "\t    Setting default values explicitly." << endl;

        mX.setCategory(DEFAULT_CATEGORY);
        mX.setFileName(DEFAULT_FILENAME);
        mX.setLineNumber(DEFAULT_LINENUMBER);
        mX.setMessage(DEFAULT_MESSAGE);
        mX.setProcessID(DEFAULT_PROCESSID);
        mX.setSeverity(DEFAULT_SEVERITY);
        mX.setThreadID(DEFAULT_THREADID);
        mX.setTimestamp(DEFAULT_TIMESTAMP);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Z == Y));          ASSERT(0 == (Z != Y));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) {
             cout << "\tTesting set/get methods." << endl
                  << "\t  Change attribute 0."    << endl;
        }

        mX.setCategory(OTHER_CATEGORY);
        ASSERT(0 == strcmp(OTHER_CATEGORY,   X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setCategory(DEFAULT_CATEGORY);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) {
             cout << "\tTesting `setMessage` and `message`" << endl;
        }
        {
            for (int i = 0; i < NUM_TEST_MSGS; ++i) {
                Obj mA;
                ASSERT(0 == strcmp("", mA.message()));
                mA.setMessage(testMsgs[i].msg);
                ASSERT(0 == strcmp(testMsgs[i].msg, mA.message()));
            }
        }

        if (veryVerbose) {
             cout << "\tTesting `messageRef`" << endl;
        }
        {
            bslstl::StringRef emptyMsgRef("", 0);
            for (int i = 0; i < NUM_TEST_MSGS; ++i) {
                Obj mA;
                bslstl::StringRef testMsgRef(testMsgs[i].msg,
                                             testMsgs[i].len2);
                ASSERT(emptyMsgRef == mA.messageRef());
                mA.messageStreamBuf().pubseekpos(0);
                mA.messageStreamBuf().sputn(testMsgs[i].msg, testMsgs[i].len2);

                bslstl::StringRef message = mA.messageRef();

                if (veryVeryVerbose) {
                    P_(testMsgRef); P_(testMsgRef.length()); P_(message);
                    P(message.length());
                }

                ASSERT(testMsgRef == message);
            }
        }

        if (veryVerbose) {
             cout << "\tTesting `clearMessage`" << endl;
        }
        {
            Obj mA;
            char testMessage[] = "test-message";
            ASSERT(0 == strcmp("", mA.message()));
            mA.setMessage(testMessage);
            ASSERT(0 == strcmp(testMessage, mA.message()));
            mA.clearMessage();
            ASSERT(0 == strcmp("", mA.message()));
        }
        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) {
             cout << "\tTesting `messageStreamBuf`" << endl;
        }
        {
            Obj mA;
            ASSERT(0 == strcmp("", mA.message()));

            char str1[] = "str1";
            char str2[] = "str2";
            char str3[] = "str3";

            ostream os(&mA.messageStreamBuf());

            os << str1;
            ASSERT(0 == strcmp("str1", mA.message()));

            os << str2;
            ASSERT(0 == strcmp("str1str2", mA.message()));

            os << str3;
            ASSERT(0 == strcmp("str1str2str3", mA.message()));

            mA.clearMessage();

            os << str1;
            ASSERT(0 == strcmp("str1", mA.message()));

            os << str2;
            ASSERT(0 == strcmp("str1str2", mA.message()));

            os << str3;
            ASSERT(0 == strcmp("str1str2str3", mA.message()));
        }
        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) {
             cout << "\tTesting `messageStream`" << endl;
        }
        {
            Obj mA;
            ASSERT(0 == strcmp("", mA.message()));

            char str1[] = "str1";
            char str2[] = "str2";
            char str3[] = "str3";

            mA.messageStream() << str1;
            ASSERT(0 == strcmp("str1", mA.message()));

            mA.messageStream() << str2;
            ASSERT(0 == strcmp("str1str2", mA.message()));

            mA.messageStream() << str3;
            ASSERT(0 == strcmp("str1str2str3", mA.message()));

            mA.clearMessage();

            mA.messageStream() << str1;
            ASSERT(0 == strcmp("str1", mA.message()));

            mA.messageStream() << str2;
            ASSERT(0 == strcmp("str1str2", mA.message()));

            mA.messageStream() << str3;
            ASSERT(0 == strcmp("str1str2str3", mA.message()));
        }
        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 1." << endl;

        mX.setFileName(OTHER_FILENAME);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(OTHER_FILENAME,   X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setFileName(DEFAULT_FILENAME);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 2." << endl;

        mX.setMessage(OTHER_MESSAGE);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(OTHER_MESSAGE,    X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setMessage(DEFAULT_MESSAGE);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 3." << endl;

        mX.setLineNumber(OTHER_LINENUMBER);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(OTHER_LINENUMBER  == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID == X.processID());
        ASSERT(DEFAULT_SEVERITY  == X.severity());
        ASSERT(DEFAULT_THREADID  == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setLineNumber(DEFAULT_LINENUMBER);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 4." << endl;

        mX.setProcessID(OTHER_PROCESSID);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(OTHER_PROCESSID    == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setProcessID(DEFAULT_PROCESSID);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 5." << endl;

        mX.setSeverity(OTHER_SEVERITY);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(OTHER_SEVERITY     == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setSeverity(DEFAULT_SEVERITY);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 6." << endl;

        mX.setThreadID(OTHER_THREADID);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(OTHER_THREADID     == X.threadID());
        ASSERT(DEFAULT_TIMESTAMP  == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setThreadID(DEFAULT_THREADID);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "\t  Change attribute 7." << endl;

        mX.setTimestamp(OTHER_TIMESTAMP);
        ASSERT(0 == strcmp(DEFAULT_CATEGORY, X.category()));
        ASSERT(0 == strcmp(DEFAULT_FILENAME, X.fileName()));
        ASSERT(0 == strcmp(DEFAULT_MESSAGE,  X.message()));
        ASSERT(DEFAULT_LINENUMBER == X.lineNumber());
        ASSERT(DEFAULT_PROCESSID  == X.processID());
        ASSERT(DEFAULT_SEVERITY   == X.severity());
        ASSERT(DEFAULT_THREADID   == X.threadID());
        ASSERT(OTHER_TIMESTAMP    == X.timestamp());
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(0 == (X == Z));          ASSERT(1 == (X != Z));
        ASSERT(0 == (Z == X));          ASSERT(1 == (Z != X));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));
        {
            Obj C(X);
            ASSERT(  C == X);
            ASSERT(!(C != X));
        }

        mY = X;
        ASSERT(1 == (Y == Y));          ASSERT(0 == (Y != Y));
        ASSERT(1 == (Y == X));          ASSERT(0 == (Y != X));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX.setTimestamp(DEFAULT_TIMESTAMP);
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(0 == (Y == Z));          ASSERT(1 == (Y != Z));

        mX = mY = Z;
        ASSERT(1 == (X == X));          ASSERT(0 == (X != X));
        ASSERT(1 == (X == Z));          ASSERT(0 == (X != Z));
        ASSERT(1 == (Y == Z));          ASSERT(0 == (Y != Z));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "Testing output operator (<<)." << endl;
        {
            char buf[1024];
            bdlsb::FixedMemOutStreamBuf obuf(buf, sizeof buf);
            bsl::ostream o(&obuf);

            Obj mX;  const Obj& X = mX;
            mX.setCategory("category");
            mX.setFileName("ball_recordattributes.t.cpp");
            mX.setLineNumber(1066);
            mX.setMessage("message");
            mX.setProcessID(74372);
            mX.setSeverity(128);
            mX.setThreadID(19);
            mX.setKernelThreadID(21);

            o << X << ends;
            bsl::string s = "[ 01JAN0001_24:00:00.000 "
                            "74372 "
                            "19 "
                            "21 "
                            "ball_recordattributes.t.cpp "
                            "1066 "
                            "category "
                            "128 "
                            "message "
                            "]";
            if (veryVeryVerbose) cout << "X buf:\n"    << buf << endl;
            if (veryVeryVerbose) cout << "Expected:\n" << s   << endl;
            ASSERT(buf == s);
        }

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "Testing `print`." << endl;
        {
#define NL "\n"
            static const struct {
                int         d_lineNum;  // source line number
                int         d_indent;   // indentation level
                int         d_spaces;   // spaces per indentation level
                const char *d_fmt_p;    // expected output format
            } DATA[] = {
                //line  indent +/-  spaces/Tab  format                // ADJUST
                //----  ----------  ----------  --------------
                { L_,    0,         -1,         "[ 01JAN0001_24:00:00.000 "
                                                "74372 "
                                                "19 "
                                                "21 "
                                                "ball_recordattributes.t.cpp "
                                                "1066 "
                                                "category "
                                                "128 "
                                                "test-message "
                                                "]"
                },

                { L_,    0,          0,        "["                           NL
                                               "01JAN0001_24:00:00.000"      NL
                                               "74372"                       NL
                                               "19"                          NL
                                               "21"                          NL
                                               "ball_recordattributes.t.cpp" NL
                                               "1066"                        NL
                                               "category"                    NL
                                               "128"                         NL
                                               "test-message"                NL
                                               "]"                           NL
                },

                { L_,    0,          2,      "["                             NL
                                             "  01JAN0001_24:00:00.000"      NL
                                             "  74372"                       NL
                                             "  19"                          NL
                                             "  21"                          NL
                                             "  ball_recordattributes.t.cpp" NL
                                             "  1066"                        NL
                                             "  category"                    NL
                                             "  128"                         NL
                                             "  test-message"                NL
                                             "]"                             NL
                },

                { L_,    1,          1,      " ["                            NL
                                             "  01JAN0001_24:00:00.000"      NL
                                             "  74372"                       NL
                                             "  19"                          NL
                                             "  21"                          NL
                                             "  ball_recordattributes.t.cpp" NL
                                             "  1066"                        NL
                                             "  category"                    NL
                                             "  128"                         NL
                                             "  test-message"                NL
                                             " ]"                            NL
                },

                { L_,    1,          2,    "  ["                             NL
                                           "    01JAN0001_24:00:00.000"      NL
                                           "    74372"                       NL
                                           "    19"                          NL
                                           "    21"                          NL
                                           "    ball_recordattributes.t.cpp" NL
                                           "    1066"                        NL
                                           "    category"                    NL
                                           "    128"                         NL
                                           "    test-message"                NL
                                           "  ]"                             NL
                },

                { L_,   -1,          2,    "["                               NL
                                           "    01JAN0001_24:00:00.000"      NL
                                           "    74372"                       NL
                                           "    19"                          NL
                                           "    21"                          NL
                                           "    ball_recordattributes.t.cpp" NL
                                           "    1066"                        NL
                                           "    category"                    NL
                                           "    128"                         NL
                                           "    test-message"                NL
                                           "  ]"                             NL
                },

                { L_,   -2,          1,     "["                              NL
                                            "   01JAN0001_24:00:00.000"      NL
                                            "   74372"                       NL
                                            "   19"                          NL
                                            "   21"                          NL
                                            "   ball_recordattributes.t.cpp" NL
                                            "   1066"                        NL
                                            "   category"                    NL
                                            "   128"                         NL
                                            "   test-message"                NL
                                            "  ]"                            NL
                },

                { L_,    2,          1,    "  ["                             NL
                                           "   01JAN0001_24:00:00.000"       NL
                                           "   74372"                        NL
                                           "   19"                           NL
                                           "   21"                           NL
                                           "   ball_recordattributes.t.cpp"  NL
                                           "   1066"                         NL
                                           "   category"                     NL
                                           "   128"                          NL
                                           "   test-message"                 NL
                                           "  ]"                             NL
                },

                { L_,    1,          3,  "   ["                              NL
                                         "      01JAN0001_24:00:00.000"      NL
                                         "      74372"                       NL
                                         "      19"                          NL
                                         "      21"                          NL
                                         "      ball_recordattributes.t.cpp" NL
                                         "      1066"                        NL
                                         "      category"                    NL
                                         "      128"                         NL
                                         "      test-message"                NL
                                         "   ]"                              NL
                },
            };
#undef NL
            enum { NUM_DATA = sizeof DATA / sizeof *DATA };

            const int SIZE = 1024; // Must be big enough to hold output string.
            const char Z1  = (char) 0xFF;  // Value 1 used for an unset char.
            const char Z2  = 0x00; // Value 2 used to represent an unset char.

            char mCtrlBuf1[SIZE];  memset(mCtrlBuf1, Z1, SIZE);
            char mCtrlBuf2[SIZE];  memset(mCtrlBuf2, Z2, SIZE);
            const char *CTRL_BUF1 = mCtrlBuf1;
            const char *CTRL_BUF2 = mCtrlBuf2;

            Obj mX;  const Obj& X = mX;
            mX.setCategory("category");
            mX.setFileName("ball_recordattributes.t.cpp");
            mX.setLineNumber(1066);
            mX.messageStreamBuf().pubseekpos(0);
            mX.messageStreamBuf().sputn("test-\0mess\0age", 14);
            mX.setProcessID(74372);
            mX.setSeverity(128);
            mX.setThreadID(19);
            mX.setKernelThreadID(21);

            for (int ti = 0; ti < NUM_DATA;  ++ti) {
                const int         IND  = DATA[ti].d_indent;
                const int         SPL  = DATA[ti].d_spaces;
                const char *const FMT  = DATA[ti].d_fmt_p;

                char buf1[SIZE], buf2[SIZE];
                memcpy(buf1, CTRL_BUF1, SIZE); // Preset buf1 to Z1 values.
                memcpy(buf2, CTRL_BUF2, SIZE); // Preset buf2 to Z2 values.

                if (veryVerbose) cout << "EXPECTED FORMAT:" << endl<<FMT<<endl;
                bdlsb::FixedMemOutStreamBuf obuf1(buf1, SIZE);
                bsl::ostream out1(&obuf1);
                X.print(out1, IND, SPL) << ends;
                bdlsb::FixedMemOutStreamBuf obuf2(buf2, SIZE);
                bsl::ostream out2(&obuf2);
                X.print(out2, IND, SPL) << ends;
                if (veryVerbose) cout << "ACTUAL FORMAT:  "<< endl<<buf1<<endl;

                const IntPtr SZ = strlen(FMT) + 3;  // Count in the two '\0'.
                const IntPtr REST = SIZE - SZ;

                ASSERTV(ti, SZ < SIZE);  // Check buffer is large enough.
                ASSERTV(ti, Z1 == buf1[SIZE - 1]);  // Check for overrun.
                ASSERTV(ti, Z2 == buf2[SIZE - 1]);  // Check for overrun.

                // Verify `buf1` and `buf2` have same conetents as `FMT`, if
                // ignore the '\0's in the middle of `buf1` and `buf2`.

                const char *p1 = FMT;
                const char *p2 = buf1;
                bsl::size_t tj, tk;
                for (tj = 0, tk = 0; tj < strlen(FMT); ++tj, ++tk) {
                    if (0 == p2[tk]) {  // Skip '\0' in the middle.
                        ++tk;
                    }
                    ASSERTV(tj, tk, p1[tj] == p2[tk]);
                }
                ASSERTV(tj, 0 == p1[tj]);
                ASSERTV(tk, 0 == p2[tk]);

                p1 = FMT;
                p2 = buf2;
                for (tj = 0, tk = 0; tj < strlen(FMT); ++tj, ++tk) {
                    if (0 == p2[tk]) {  // Skip '\0' in the middle.
                        ++tk;
                    }
                    ASSERTV(tj, tk, p1[tj] == p2[tk]);
                }
                ASSERTV(tj, 0 == p1[tj]);
                ASSERTV(tk, 0 == p2[tk]);

                // Verify the rest parts of `buf1` and `buf2` are untouched.

                ASSERTV(ti,  0 == memcmp(buf1 + SZ, CTRL_BUF1 + SZ, REST));
                ASSERTV(ti,  0 == memcmp(buf2 + SZ, CTRL_BUF2 + SZ, REST));
            }
        }

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "Test that the internal memory management "
                                 "system is hooked up properly." << endl;
        {
            char memory[2048];
            bdlma::BufferedSequentialAllocator a(memory, sizeof memory);

            Obj *doNotDeleteMe = new(a.allocate(sizeof(Obj))) Obj(&a);
            Obj& mX = *doNotDeleteMe;  const Obj& X = mX;
            mX.setCategory("a_string_long_enough_to_trigger_allocation");
            mX.setFileName("a_string_long_enough_to_trigger_allocation");
            mX.setMessage("a_string_long_enough_to_trigger_allocation");

            new(a.allocate(sizeof(Obj))) Obj(X, &a);

            // No destructor is called; will produce memory leak in purify
            // if internal allocators are not hooked up properly.
        }

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

        if (veryVerbose) cout << "Test interaction between message clobbering "
                                 "via operator= and streaming." << endl;

        for (int i = 0; i != NUM_TEST_MSGS; ++i) {
            for (int j = 0; j != NUM_TEST_MSGS; ++j) {
                Obj mX, mY;
                mX.messageStream() << testMsgs[i].msg;
                LOOP2_ASSERT(i, j, mX.messageRef() == testMsgs[i].msg);

                mY.setMessage(PALATE_CLEANSER1.c_str());
                mX = mY;
                LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER1);

                mX.messageStream() << testMsgs[j].msg;
                LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER1 +
                                                          testMsgs[j].msg);

                mX.messageStream()
                    << bsl::hex
                    << bsl::setw(1)
                    << bsl::setprecision(1)
                    << bsl::setfill('*');
                mY.messageStream()
                    << bsl::hex
                    << bsl::setw(1)
                    << bsl::setprecision(1)
                    << bsl::setfill('*');
                mX.messageStream().exceptions(std::ios_base::failbit);
                mX.messageStream().tie(&bsl::cout);

                mY.setMessage(PALATE_CLEANSER2.c_str());
                mX = mY;
                LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER2);
                LOOP2_ASSERT(i, j, mX.messageStream().flags() ==
                                                       REF_STREAM.flags());
                LOOP2_ASSERT(i, j, mX.messageStream().width() ==
                                                       REF_STREAM.width());
                LOOP2_ASSERT(i, j, mX.messageStream().fill() ==
                                                       REF_STREAM.fill());
                LOOP2_ASSERT(i, j, mX.messageStream().precision() ==
                                                   REF_STREAM.precision());
                LOOP2_ASSERT(i, j, mX.messageStream().rdstate() ==
                                                     REF_STREAM.rdstate());
                LOOP2_ASSERT(i, j, mX.messageStream().exceptions() ==
                                                  REF_STREAM.exceptions());
                LOOP2_ASSERT(i, j, mX.messageStream().tie() ==
                                                         REF_STREAM.tie());
                {
                    bsl::ostream ostr(&mX.messageStreamBuf());
                    ostr << testMsgs[j].msg;
                }
                LOOP2_ASSERT(i, j, mX.messageRef() == PALATE_CLEANSER2 +
                                                          testMsgs[j].msg);
            }
        }
      } break;
      case 1: {
        // --------------------------------------------------------------------
        // BREATHING TEST
        //
        // Concerns:
        //   We want to exercise basic value-semantic functionality.  In
        //   particular, we want to demonstrate a base-line level of correct
        //   operation.  In addition, we would like to exercise objects with
        //   potentially different internal organizations representing the
        //   same value.
        //
        // Plan:
        //   Create four objects using both the default and copy constructors.
        //   Exercise these objects using primary manipulators, basic
        //   accessors, equality operators, and the assignment operator.
        //   Invoke the primary manipulator [1&7], copy constructor [2&8],
        //   and assignment operator [10&11].  Try aliasing with assignment
        //   for a non-empty instance [11] and allow the result to
        //   leave scope, enabling the destructor to assert internal object
        //   invariants.  Display object values frequently in verbose mode.
        //
        //    1. Create an object x1 (default ctor).
        //    2. Create a second object x2 (copy from x1).
        //    3. Set processID and threadID for x1 and x2.
        //    4. Set lineNumber and severity for x1.
        //    5. Set lineNumber and severity for x2. (different)
        //    6. Set timeStamp for x1 and x2.
        //    7. Create a third object x3 (explicit ctor).
        //    8. Create a fourth object x4 (copy of x3).
        //    9. Set fileName, category, and message for x3.
        //   10. Assign x2 = x1, x3 = x4
        //   11. Assign x4 = x4 (aliasing).
        //
        // Testing:
        //   This "test" *exercises* basic functionality, but *tests* nothing.
        //
        // --------------------------------------------------------------------

        if (verbose) cout << endl << "BREATHING TEST" << endl
                                  << "==============" << endl;

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 1. Create an object x1 (default ctor)"
                              << endl;

        Obj mX1(&testAllocator);                const Obj& X1 = mX1;
        if (veryVeryVerbose) { T_ P(X1); }

        if (veryVerbose) cout << "\ta. Try equality operators -- x1 <op> x1."
                              << endl;

        ASSERT(1 == (X1 == X1));                ASSERT(0 == (X1 != X1));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose)
            cout << "\n 2. Create a second object x2 (copy from x1)" << endl;

        Obj mX2(X1, &testAllocator);            const Obj& X2 = mX2;
        if (veryVeryVerbose) { T_ P(X2); }

        if (veryVerbose) {
            cout << "\ta. Try equality operators -- x2 <op> x1, x2."
                 << endl;
        }

        ASSERT(1 == (X2 == X1));                ASSERT(0 == (X2 != X1));
        ASSERT(1 == (X2 == X2));                ASSERT(0 == (X2 != X2));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 3. Set processID and threadID." << endl;

        mX1.setProcessID(12345);                mX2.setProcessID(12345);
        mX1.setThreadID(678);                   mX2.setThreadID(678);
        if (veryVeryVerbose) { T_ P(X1); }
        if (veryVeryVerbose) { T_ P(X2); }

        if (veryVerbose) {
            cout << "\ta. Try equality operators -- x2 <op> x1, x2."
                 << endl;
        }

        ASSERT(1 == (X2 == X1));                ASSERT(0 == (X2 != X1));
        ASSERT(1 == (X2 == X2));                ASSERT(0 == (X2 != X2));
        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 4. Set lineNumber and severity for x1."
                              << endl;

        mX1.setLineNumber(L_);
        mX1.setSeverity(1);
        if (veryVeryVerbose) { T_ P(X1); }

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 5. Set lineNumber and severity for x2."
                              << endl;

        mX2.setLineNumber(L_);
        mX2.setSeverity(1);
        if (veryVeryVerbose) { T_ P(X2); }

        if (veryVerbose) cout << "\ta. Try equality operators -- x2 <op> x1"
                                 " (should be different)" << endl;

        ASSERT(0 == (X2 == X1));                ASSERT(1 == (X2 != X1));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 6. Set timeStamp for x1 and x2." << endl;

        bdlt::Datetime TIMESTAMP =
                            bdlt::EpochUtil::convertFromTimeT(time(0));  // now

        mX1.setTimestamp(TIMESTAMP);
        mX2.setTimestamp(TIMESTAMP);
        if (veryVeryVerbose) { T_ P(X1); }
        if (veryVeryVerbose) { T_ P(X2); }

        if (veryVerbose) cout << "\ta. Try equality operators -- x2 <op> x1"
                                 " (should be different)" << endl;

        ASSERT(0 == (X2 == X1));                ASSERT(1 == (X2 != X1));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose)
            cout << "\n 7. Create a third object x3 (explicit ctor)." << endl;

        const char *CATEGORY       = "Bonds";
        const char *FILENAME       = "bondmarket.cpp";
        const int   LINENUMBER     = L_;
        const char *MESSAGE        = "Bond market is closed.";
        const int   PROCESSID      = 234178;
        const int   SEVERITY       = 128;
        const int   THREADID       = 15;
        const int   KERNELTHREADID = 19;

        Obj mX3(TIMESTAMP,
                PROCESSID,
                THREADID,
                KERNELTHREADID,
                FILENAME,
                LINENUMBER,
                CATEGORY,
                SEVERITY,
                MESSAGE,
                &testAllocator);
        const Obj& X3 = mX3;
        if (veryVeryVerbose) { T_ P(X3); }

        if (veryVerbose) cout << "\ta. Validate getter functions." << endl;

        ASSERT(0 == strcmp(X3.category(), CATEGORY));
        ASSERT(0 == strcmp(X3.fileName(), FILENAME));
        ASSERT(0 == strcmp(X3.message(), MESSAGE));
        ASSERT(X3.lineNumber() == LINENUMBER);
        ASSERT(X3.processID() == PROCESSID);
        ASSERT(X3.threadID() == THREADID);
        ASSERT(X3.kernelThreadID() == KERNELTHREADID);
        ASSERT(X3.timestamp() == TIMESTAMP);
        ASSERT(X3.severity() == SEVERITY);

        if (veryVerbose) cout << "\tb. Try equality operators -- x3 <op> x3."
                              << endl;

        ASSERT(1 == (X3 == X3));                ASSERT(0 == (X3 != X3));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose)
            cout << "\n 8. Create a fourth object x4 (copy of x3)." << endl;

        Obj mX4(X3, &testAllocator);            const Obj& X4 = mX4;
        if (veryVeryVerbose) { T_ P(X4); }

        if (veryVerbose) {
            cout << "\ta. Try equality operators -- x4 <op> x4, x3."
                 << endl;
        }

        ASSERT(1 == (X4 == X3));                ASSERT(0 == (X4 != X3));
        ASSERT(1 == (X4 == X4));                ASSERT(0 == (X4 != X4));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose)
            cout << "\n 9. Set fileName, category, message for x3." << endl;

        const char *CAT = "Testing";
        const char *FN  = "Myfile.cpp";
        const char *MSG = "This message validates the set function.";
        mX3.setCategory(CAT);
        mX3.setFileName(FN);
        mX3.setMessage(MSG);
        if (veryVeryVerbose) { T_ P(X3); }

        if (veryVerbose) cout << "\ta. Validate setters with getters" << endl;

        ASSERT(0 == strcmp(X3.category(), CAT));
        ASSERT(0 == strcmp(X3.fileName(), FN));
        ASSERT(0 == strcmp(X3.message(),  MSG));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 10. Assign x2 = x1, x3 = x4." << endl;

        mX2 = X1;
        if (veryVeryVerbose) { T_ P(X2); }
        mX3 = X4;
        if (veryVeryVerbose) { T_ P(X3); }

        if (veryVerbose)
            cout << "\ta. Verify equality -- x2 <op> x1, x3 <op> x4." << endl;

        ASSERT(1 == (X2 == X1));                ASSERT(0 == (X2 != X1));
        ASSERT(1 == (X3 == X4));                ASSERT(0 == (X3 != X4));

        // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
        if (veryVerbose) cout << "\n 11. Assign x4 = x4." << endl;

        mX4 = X4;
        if (veryVeryVerbose) { T_ P(X4); }

        if (veryVerbose) cout << "\ta. Verify identify -- x4 <op> x3. "
                                 "(x4 == x3 from previous step)" << endl;

        ASSERT(1 == (X4 == X3));                ASSERT(0 == (X4 != X3));

        if (veryVerbose) cout << "\tb. Verify equality -- x4 <op> x4." << endl;

        ASSERT(1 == (X4 == X4));                ASSERT(0 == (X4 != X4));

        if (veryVerbose)
            cout << "Test complete - deallocating memory." << endl;

      } break;
      default: {
        cerr << "WARNING: CASE `" << test << "' NOT FOUND." << endl;
        testStatus = -1;
      }
    }

    if (testStatus > 0) {
        cerr << "Error, non-zero test status = " << testStatus << "." << endl;
    }
    return testStatus;
}

// ----------------------------------------------------------------------------
// Copyright 2015 Bloomberg Finance L.P.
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
