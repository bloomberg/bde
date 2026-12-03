// bslmt_turnstile.t.cpp                                              -*-C++-*-
#include <bslmt_turnstile.h>

#include <bslmt_barrier.h>
#include <bslmt_mutex.h>
#include <bslmt_threadutil.h>
#include <bslmt_timedcompletionguard.h>

#include <bslim_testutil.h>

#include <bsls_atomic.h>
#include <bsls_systemtime.h>
#include <bsls_timeinterval.h>

#include <bsls_stopwatch.h>
#include <bsls_types.h>

#include <bsl_cmath.h>
#include <bsl_cstdio.h>
#include <bsl_cstdlib.h>
#include <bsl_iostream.h>
#include <bsl_sstream.h>
#include <bsl_string.h>
#include <bsl_vector.h>

using namespace BloombergLP;

using bsl::cout;
using bsl::cerr;
using bsl::endl;
using bsl::flush;

//=============================================================================
//                                   TEST PLAN
//-----------------------------------------------------------------------------
//                                   Overview
//                                   --------
//
// The component under test has state, but not value.  State transitions must
// be confirmed explicitly.  The timing functions can be verified to a
// reasonable degree using the `bsls::Stopwatch::elapsedTime()` function to
// measure intervals.
//-----------------------------------------------------------------------------
// CREATORS
// [ 4] bslmt::Turnstile(
//              double                   rate,
//              const bsls::TimeInterval& startTime = bsls::TimeInterval(0));
// [ 1] ~bslmt::Turnstile();
//
// MANIPULATORS
// [ 2] bsls::Types::Int64 waitTurn();
// [ 3] void reset(doublerate, const bsls::TimeInterval& startTime);
//
// ACCESSORS
// [ 2] bsls::Types::Int64 lagTime() const;
//-----------------------------------------------------------------------------
// [ 6] USAGE EXAMPLE
// [ 1] BREATHING TEST
// [ 5] MULTI-THREADED TEST
//-----------------------------------------------------------------------------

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

//=============================================================================
//                       SEMI-STANDARD TEST OUTPUT MACROS
//-----------------------------------------------------------------------------
// The following macros facilitate thread-safe streaming to standard output.

static bslmt::Mutex coutMutex;

#define COUT  coutMutex.lock();                                               \
              { bsl::cout << bslmt::ThreadUtil::selfIdAsInt() << ": "
#define ENDL  bsl::endl;  } coutMutex.unlock()
#define FLUSH bsl::flush; } coutMutex.unlock()

// ============================================================================
//            GLOBAL TYPES, CONSTANTS, AND VARIABLES FOR TESTING
// ----------------------------------------------------------------------------
typedef bslmt::Turnstile    Obj;
typedef bsls::Types::Int64 Int64;

const double EPSILON = 0.035;          // 35 milliseconds

enum { k_USPS = 1000000 };  // microseconds per second

static int verbose = 0;
static int veryVerbose = 0;
static int veryVeryVerbose = 0;
static int veryVeryVeryVerbose = 0;

// ============================================================================
//                    GLOBAL HELPER FUNCTIONS FOR TESTING
// ----------------------------------------------------------------------------

#define CREATETHREAD(h, f)     \
    if (0 != bslmt::ThreadUtil::create(&h, f)) { \
        bslmt::ThreadUtil::microSleep(0, 1); \
        if (0 != bslmt::ThreadUtil::create(&h, f)) { \
            bslmt::ThreadUtil::microSleep(0, 3); \
            if (0 != bslmt::ThreadUtil::create(&h, f)) { \
                cout << "`create` failed.  Thread quota exceeded?" \
                     << bsl::endl; \
                ASSERT(false); \
            } \
        } \
    }

class WaitTurnAndSleepCallbackJob {

    bslmt::Turnstile  *d_turnstile;
    bsls::AtomicInt   *d_counter;
    bslmt::Barrier    *d_barrier;
    bsls::TimeInterval d_sleepInterval;
    bsls::TimeInterval d_stopTime;

  public:
    WaitTurnAndSleepCallbackJob(bslmt::Turnstile          *turnstile,
                                bsls::AtomicInt           *counter,
                                bslmt::Barrier            *barrier,
                                const bsls::TimeInterval&  sleepInterval,
                                const bsls::TimeInterval&  stopTime)
    : d_turnstile(turnstile)
    , d_counter(counter)
    , d_barrier(barrier)
    , d_sleepInterval(sleepInterval)
    , d_stopTime(stopTime)
    {}

    void operator()() {
        d_barrier->wait();

        do {
            Int64 wt = d_turnstile->waitTurn();

            int value = ++*d_counter;

            bslmt::ThreadUtil::sleep(d_sleepInterval);

            ASSERT(0 < d_turnstile->lagTime());

            if (veryVerbose) {
                COUT << "wt = " << wt << ", counter = " << value
                     << ENDL;
            }
        } while (bsls::SystemTime::nowRealtimeClock() < d_stopTime);
    }
};

/// Call `waitTurn` on a turnstile and increment a counter until both the
/// stop time has been reached and the counter has reached a minimum value.
class WaitTurnCallbackJob {

    bslmt::Turnstile   *d_turnstile;
    bsls::AtomicInt    *d_counter;
    bslmt::Barrier     *d_barrier;
    bsls::TimeInterval  d_stopTime;
    int                 d_minCount;

  public:

    /// Create a job that, after waiting on the specified `barrier`,
    /// repeatedly calls `waitTurn` on the specified `turnstile` and
    /// increments the specified `counter` until the current time (using the
    /// realtime clock) is at or after the specified `stopTime` and `counter`
    /// is at least the specified `minCount`.
    WaitTurnCallbackJob(bslmt::Turnstile          *turnstile,
                        bsls::AtomicInt           *counter,
                        bslmt::Barrier            *barrier,
                        const bsls::TimeInterval&  stopTime,
                        int                        minCount)
    : d_turnstile(turnstile)
    , d_counter(counter)
    , d_barrier(barrier)
    , d_stopTime(stopTime)
    , d_minCount(minCount)
    {}

    void operator()() {
        d_barrier->wait();

        do {
            Int64 wt = d_turnstile->waitTurn();

            int value = ++*d_counter;

            if (veryVerbose) {
                COUT << "wt = " << wt << ", counter = " << value
                     << ENDL;
            }
        } while (bsls::SystemTime::nowRealtimeClock() < d_stopTime
              || *d_counter < d_minCount);
    }
};

/// Return the current time, in microseconds, according to the monotonic
/// clock (which is the clock used by `bslmt::Turnstile`).
static
Int64 nowUs()
{
    return bsls::SystemTime::nowMonotonicClock().totalMicroseconds();
}

static
void processorWithTurnstile(
        double  rate,
        double  duration,
        double *elapsedTime)
{
    // Write the specified `message` to the specified `stream` at the specified
    // `rate` (given in messages per second) for the specified `duration`.

    bsls::Stopwatch timer;
    bslmt::Turnstile turnstile(rate);
    double          elapsed = 0.0;
    int             numTurns = static_cast<int>(rate * duration);

    ASSERT(static_cast<double>(numTurns) == rate * duration);  // integral

    timer.start();
    for (int i = 0; i < numTurns; ++i) {
        turnstile.waitTurn();
        double rv = bsl::sqrt(static_cast<double>(i));
        (void) rv;
        elapsed = timer.elapsedTime();
    }

    *elapsedTime = elapsed;
}

static
void processorWithSleep(
        double  rate,
        double  duration,
        double *elapsedTime)
{
    // Write the specified `message` to the specified `stream` at the specified
    // `rate` (given in messages per second) for the specified `duration`.

    bsls::Stopwatch timer;
    int             sleepInterval = static_cast<int>(1000000 / rate);  // usec
    double          elapsed = 0.0;
    int             numTurns = static_cast<int>(rate * duration);

    ASSERT(static_cast<double>(numTurns) == rate * duration);  // integral

    timer.start();
    for (int i = 0; i < numTurns; ++i) {
        double rv = bsl::sqrt(static_cast<double>(i));
        (void) rv;
        if (i + 1 == numTurns) break;
        bslmt::ThreadUtil::microSleep(sleepInterval);
        elapsed = timer.elapsedTime();
    }

    *elapsedTime = elapsed;
}

// ============================================================================
//                   FUNCTIONS FOR TESTING USAGE EXAMPLES
// ----------------------------------------------------------------------------

///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Basic Usage
/// - - - - - - - - - - -
// The following example illustrates the use of `bslmt::Turnstile` to control
// the rate of output being written to a specified output stream.  The example
// function, `heartbeat`, prints a specified message at a specified rate for a
// specified duration.  An instance of `bsls::Stopwatch` is used to measure
// time against the specified duration.
// ```
    static void heartbeat(bsl::ostream&       stream,
                          const bsl::string&  message,
                          double              rate,
                          double              duration)
    {
        // Write the specified `message` to the specified `stream` at the
        // specified `rate` (given in messages per second) for the specified
        // `duration`.

        bsls::Stopwatch  timer;
        timer.start();
        bslmt::Turnstile turnstile(rate);

        while (true) {
            turnstile.waitTurn();
            if (timer.elapsedTime() >= duration) {
                break;
            }
            stream << message;
        }
    }
// ```
// The benefits of using `bslmt::Turnstile` in the above example, as opposed to
// simply calling `sleep` in a loop, are twofold.  Firstly, `bslmt::Turnstile`
// automatically accounts for drift caused by additional processing, so the
// loop is allowed to execute immediately if the program fails to execute the
// loop at the specified `rate`.  Secondly, computing the sleep time and
// executing the sleep call, are encapsulated in the turnstile component, which
// improves the overall readability of the program.

// ============================================================================
//                               MAIN PROGRAM
// ----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    int test = (argc > 1) ? bsl::atoi(argv[1]) : 0;

    verbose = (argc > 2);
    veryVerbose = (argc > 3);
    veryVeryVerbose = (argc > 4);
    veryVeryVeryVerbose = (argc > 5);

    cout << "TEST " << __FILE__ << " CASE " << test << endl;

    bslmt::TimedCompletionGuard completionGuard;
    {
        char s[1024];

        snprintf(s, sizeof s, "case %i", test);
        ASSERT(0 == completionGuard.guard(bsls::TimeInterval(90, 0), s));
    }

    switch (test) { case 0:
      case 7: {
        // --------------------------------------------------------------------
        // TESTING USAGE EXAMPLE 1
        //
        // Concerns:
        //   The usage example provided in the component header file must
        //   compile, link, and execute as shown.
        //
        // Plan:
        //   Incorporate the usage example from the header file into the test
        //   driver.  Make use of existing test apparatus by instantiating
        //   objects with a `bslma::TestAllocator` object where applicable.
        //   Additionally, replace all calls to `assert` in the usage example
        //   with calls to `ASSERT`.  This now becomes the source, which is
        //   then "copied" back to the header file by reversing the above
        //   process.
        //
        // Testing:
        //   USAGE EXAMPLE 1
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Testing Usage Example" << endl
                 << "=====================" << endl;
        }

        const double RATE = 10;
        const double DURATION = 1.0;

        const bsl::string MESSAGE = "1234567890";
        const bsl::size_t MSGLEN  = MESSAGE.length();

        bsls::Stopwatch    timer;
        bsl::ostringstream oss;
        timer.start();
        heartbeat(oss, MESSAGE, RATE, DURATION - EPSILON);
        timer.stop();

        double       elapsed = timer.elapsedTime();

        LOOP_ASSERT(elapsed,
                   DURATION - EPSILON <= elapsed && elapsed <= DURATION + 1.0);

        // The turnstile does not permit more than `RATE * DURATION` turns in
        // the elapsed time.  Typically, all of these turns are taken, but on a
        // heavily loaded host a turn may be delayed past the end of the
        // duration, and hence not taken, so only verify at least half of the
        // messages were written.

        const bsl::size_t LENGTH = oss.str().length();

        LOOP_ASSERT(LENGTH, 0 == LENGTH % MSGLEN);
        LOOP_ASSERT(LENGTH, static_cast<double>(LENGTH) >=
                          RATE * DURATION * static_cast<double>(MSGLEN) / 2.0);
        LOOP_ASSERT(LENGTH, static_cast<double>(LENGTH) <=
                                RATE * DURATION * static_cast<double>(MSGLEN));

        if (veryVerbose) {
            P_(RATE);    P(RATE * DURATION * (double) MESSAGE.length());
            P_(elapsed); P(oss.str().length());
        }
      }  break;
      case 6: {
        // --------------------------------------------------------------------
        // CONCERN: MULTI-THREADED TEST (LAG)
        //
        // Concerns:
        //   - That the turnstile lags when multiple threads call `waitTurn` at
        //   lower than the configured rate.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 50.  Create
        //   multiple threads bound to a callback that calls `waitTurn`,
        //   increments an atomic counter, and then sleeps.  Start the threads.
        //   Join the threads, and verify that the value of the counter is
        //   less than the expected number of turns.
        //
        // Testing:
        //   Concern: Multi-Threaded Test (Lag)
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Concern: Multi-Threaded Test (Lag)" << endl
                 << "==================================" << endl;
        }

        const bsls::TimeInterval OFFSET(1.0);        // turnstile start offset
        const double            RATE        = 50.0;
        const int               NUM_TURNS   = 50;
        const int               NUM_THREADS = 3;

        bsls::TimeInterval stopTime(bsls::SystemTime::nowRealtimeClock());
        stopTime.addMilliseconds(2 * OFFSET.totalMilliseconds());

        Obj        mX(RATE, OFFSET);
        const Obj& X = mX;

        bsl::vector<bslmt::ThreadUtil::Handle> handles;
        bsls::AtomicInt                        counter;
        bsls::TimeInterval                     sleepInterval(0.075);  // 75ms
        bslmt::Barrier                         barrier(NUM_THREADS + 1);
        handles.reserve(NUM_THREADS);

        ASSERT(10 < sleepInterval.totalMilliseconds());
            // Guarantee that the threads will sleep

        for (int i = 0; i < NUM_THREADS; ++i) {
            bslmt::ThreadUtil::Handle handle;
            CREATETHREAD(handle,
                         WaitTurnAndSleepCallbackJob(&mX,
                                                     &counter,
                                                     &barrier,
                                                     sleepInterval,
                                                     stopTime));
            handles.push_back(handle);
        }

        barrier.wait();

        // Cleanup threads
        for (int i = 0; i < (int) handles.size(); ++i) {
            ASSERT(0 == bslmt::ThreadUtil::join(handles[i]));
        }

        ASSERT(0         < X.lagTime());
        ASSERT(NUM_TURNS > counter);
        if (NUM_TURNS <= counter) {
            P_(NUM_TURNS); P(counter);
        }
        if (veryVerbose) {
            P_(sleepInterval); P_(NUM_TURNS); P(counter);
        }
      }  break;
      case 5: {
        // --------------------------------------------------------------------
        // CONCERN: MULTI-THREADED TEST
        //
        // Concerns:
        //   - That calling `waitTurn` from multiple threads is thread-safe.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 8.  Create
        //   multiple threads bound to a callback that calls `waitTurn`, and
        //   then increments an atomic counter, until a stop time has passed
        //   and the counter has reached the expected number of turns (so a
        //   heavily loaded host does not cause a spurious failure).  Start the
        //   threads.  Join the threads, and verify that the value of the
        //   counter is at least the expected number of turns, and does not
        //   exceed the number of turns the rate allows in the elapsed time.
        //
        // Testing:
        //   Concern: Multi-Threaded Test
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Concern: Multi-Threaded Test (No Lag)" << endl
                 << "=====================================" << endl;
        }

        const bsls::TimeInterval OFFSET(1.0);        // turnstile start offset
        const double            RATE        = 8;
        const int               NUM_TURNS   = 8;
        const int               NUM_THREADS = 3;

        bsls::TimeInterval stopTime(bsls::SystemTime::nowRealtimeClock());
        stopTime.addMilliseconds(2 * OFFSET.totalMilliseconds());

        const bsls::TimeInterval begin = bsls::SystemTime::nowMonotonicClock();

        Obj mX(RATE, OFFSET);

        bsl::vector<bslmt::ThreadUtil::Handle> handles;
        bsls::AtomicInt                        counter;
        bslmt::Barrier                         barrier(NUM_THREADS + 1);
        handles.reserve(NUM_THREADS);
        for (int i = 0; i < NUM_THREADS; ++i) {
            bslmt::ThreadUtil::Handle handle;
            CREATETHREAD(handle,
                         WaitTurnCallbackJob(&mX,
                                             &counter,
                                             &barrier,
                                             stopTime,
                                             NUM_TURNS));
            handles.push_back(handle);
        }

        barrier.wait();

        // Cleanup threads
        for (int i = 0; i < (int) handles.size(); ++i) {
            ASSERT(0 == bslmt::ThreadUtil::join(handles[i]));
        }

        const bsls::TimeInterval end = bsls::SystemTime::nowMonotonicClock();

        LOOP_ASSERT(counter, NUM_TURNS <= counter);

        // The first turn is not available before `begin + OFFSET`, and each
        // subsequent turn is not available until `1 / RATE` seconds after the
        // previous one, so the number of turns taken by `end` is bounded
        // regardless of how heavily loaded the host is.  Allow one extra turn
        // for `waitTurn` returning slightly early (`minTimeToCallSleep`, and
        // timer granularity on some platforms).

        const int maxTurns = static_cast<int>(
                     (end - begin - OFFSET).totalSecondsAsDouble() * RATE) + 2;

        ASSERTV(counter, maxTurns, counter <= maxTurns);
      }  break;
      case 4: {
        // --------------------------------------------------------------------
        // TESTING ALTERNATE CONSTRUCTORS
        //
        // Concerns:
        //   - That calling `waitTurn` after constructing a turnstile with
        //     a specified start time blocks until that time.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 1, and a start
        //   time offset of 1 second; and a non-modifiable reference to `mX`
        //   named `X`.  Call `waitTurn` on `mX` and `lagTime` on `X`.  Verify
        //   that the result of both calls is positive, indicating that the
        //   caller is not lagging, and that some wait time is incurred.
        //
        // Testing:
        //   bslmt::Turnstile(
        //       double                   rate,
        //       const bsls::TimeInterval& startTime = bsls::TimeInterval(0));
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Testing Alternate Constructors" << endl
                 << "==============================" << endl;
        }

        const double            RATE = 1.0;
        const bsls::TimeInterval OFFSET(1.0); // turnstile start offset (1 sec)

        Obj        mX(RATE, OFFSET);
        const Obj& X = mX;

        Int64 lt =  X.lagTime();
        Int64 wt = mX.waitTurn();
        ASSERT(0 == lt);  // not lagging since start time is offset
        ASSERT(0 <  wt);  // first turn cannot be taken immediately

        if (veryVerbose) {
            P_(wt); P(lt);
        }

      }  break;
      case 3: {
        // --------------------------------------------------------------------
        // TESTING FUNCTION `reset`
        //
        // Concerns:
        //   - That the next turn may be taken immediately after calling
        //     `reset`.
        //
        //   - That `reset` does not interrupt threads blocked on `waitTurn`.
        //
        //   - That calling `waitTurn` after resetting a turnstile with
        //     a specified start time blocks until that time.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 1, and a
        //   non-modifiable reference to `mX` named `X`.  Call `waitTurn` on
        //   `mX` and `lagTime` on `X` to establish that the caller waits on
        //   the turnstile and that the caller is not lagging.  Then, call
        //   `reset` with the same rate.  Call `waitTurn` on `mX`, and verify
        //   that the result is 0.  Sleep for twice the maximum wait time, and
        //   call `waitTurn` and `lagTime` again to establish that the caller
        //   is lagging.  Then, call `reset` again with the same rate.  Verify
        //   that the result of `waitTurn` is again 0.  Finally, call `reset`
        //   with the same rate and an offset of 1 second.  Call `waitTime` on
        //   `mX` and `lagTime` on `X`.  Verify that `waitTime` returns a
        //   positive value, and that the caller is not lagging.
        //
        // Testing:
        //   void reset(
        //      double                   rate,
        //      const bsls::TimeInterval& startTime = bsls::TimeInterval(0));
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Testing Function `reset`" << endl
                 << "========================" << endl;
        }

        const double            RATE = 1.0;
        const bsls::TimeInterval OFFSET(1.0); // turnstile reset offset (1 sec)

        // `lagTime` is positive only if the current time is past the time at
        // which the next turn is due, and `waitTurn` returns 0 if the turn it
        // takes is due less than `minTimeToCallSleep` after the current time.
        // On a heavily loaded host, the calling thread can be delayed (e.g.,
        // descheduled, or woken late from the sleep in `waitTurn`) for longer
        // than an interval, after which the "not lagging" and "incurs wait"
        // checks below legitimately fail.  So, record the time, `start`, just
        // before constructing or resetting `mX`.  The `n`th turn (counting
        // from 0) after that is due no earlier than
        // `start + offset + n * INTERVAL`, so excuse a failed check only if
        // at least that much time (less `MIN_SLEEP` for `waitTurn`) has
        // elapsed since `start`.

        const Int64 INTERVAL  = k_USPS;  // turnstile interval at `RATE`
        const Int64 MIN_SLEEP = 100;     // default `minTimeToCallSleep`
        const Int64 OFFSET_US = OFFSET.totalMicroseconds();

        Int64      start = nowUs();
        Obj        mX(RATE);
        const Obj& X = mX;
        Int64      lt;
        Int64      wt;

        ASSERT(0 <=  X.lagTime());   // (likely) lagging on the first turn
        ASSERT(0 == mX.waitTurn());  // first turn can be taken immediately
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= INTERVAL);
        wt = mX.waitTurn();          // second turn incurs wait
        ASSERTV(wt, 0 < wt || nowUs() - start >= INTERVAL - MIN_SLEEP);
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= 2 * INTERVAL);

        start = nowUs();
        mX.reset(RATE);
        ASSERT(0 <=  X.lagTime());   // (likely) lagging after `reset`
        ASSERT(0 == mX.waitTurn());  // first turn can be taken immediately
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= INTERVAL);
        wt = mX.waitTurn();          // second turn incurs wait
        ASSERTV(wt, 0 < wt || nowUs() - start >= INTERVAL - MIN_SLEEP);
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= 2 * INTERVAL);

        bslmt::ThreadUtil::microSleep(3 * k_USPS);
        ASSERT(0 == mX.waitTurn());
        ASSERT(0 <   X.lagTime());   // lagging after sleep

        start = nowUs();
        mX.reset(RATE);
        ASSERT(0 <=  X.lagTime());   // (likely) lagging after `reset`
        ASSERT(0 == mX.waitTurn());  // first turn can be taken immediately
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= INTERVAL);
        wt = mX.waitTurn();          // second turn incurs wait
        ASSERTV(wt, 0 < wt || nowUs() - start >= INTERVAL - MIN_SLEEP);
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= 2 * INTERVAL);

        start = nowUs();
        mX.reset(RATE, OFFSET);
        lt = X.lagTime();            // not lagging after `reset`
        ASSERTV(lt, 0 == lt || nowUs() - start >= OFFSET_US);
        wt = mX.waitTurn();          // first turn incurs wait
        ASSERTV(wt, 0 < wt || nowUs() - start >= OFFSET_US - MIN_SLEEP);
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= OFFSET_US + INTERVAL);
        wt = mX.waitTurn();          // second turn incurs wait
        ASSERTV(wt,
                0 < wt
             || nowUs() - start >= OFFSET_US + INTERVAL - MIN_SLEEP);
        lt = X.lagTime();            // not lagging
        ASSERTV(lt, 0 == lt || nowUs() - start >= OFFSET_US + 2 * INTERVAL);
      }  break;
      case 2: {
        // --------------------------------------------------------------------
        // TESTING FUNCTION `waitTurn`
        //
        // Concerns:
        //   - That `waitTurn` returns a positive value that is within a small
        //     epsilon of the expected wait time when waiting is required.
        //
        //   - That `lagTime` returns 0 when turns are taken at or above the
        //     specified rate.
        //
        //   - That `waitTurn` returns 0 when turns are taken more slowly than
        //     the specified rate.
        //
        //   - That `lagTime` returns a positive value when turns are taken
        //     more slowly than the specified rate.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 10.0, and a
        //   non-modifiable reference to `mX` named `X`.  In a loop, call
        //   `waitTurn` on `mX` and `lagTime` on `X`.  Verify that the result
        //   of `waitTime` is within 10ms of the expected maximum wait time,
        //   and that the result of `lagTime` is 0.  Then, sleep for
        //   twice the maximum wait time, and very that the result of
        //   `waitTime` is 0, and the result of `lagTime` is positive.
        //
        // Testing:
        //   bsls::Types::Int64 waitTurn();
        //   bsls::Types::Int64 lagTime() const;
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Testing Function `waitTurn`" << endl
                 << "===========================" << endl;
        }

        // Turns are taken at or above the specified rate

        const double RATE = 5.0;
        const double WT   = 1.0 / RATE;  // max wait time for each turn
        const Int64  WTUB = static_cast<Int64>(static_cast<double>(k_USPS)
                                   * (WT + EPSILON));  // upper bound wait time

        if (verbose) {
            P_(RATE)   P_(WT)  P(WTUB);
        }

        Obj        mX(RATE);
        const Obj& X = mX;

        int numTurns = static_cast<int>(RATE);

        ASSERT(0 <=  X.lagTime());   // (likely) lagging on the first turn
        ASSERT(0 == mX.waitTurn());  // first turn can be taken immediately

        // First, burn a turn.  This incurs a wait, but a smaller wait than the
        // maximum (since some processing has already been done).  After taking
        // two turns, subsequent calls to `waitTurn` should incur (close to)
        // the maximum wait time.
        mX.waitTurn();
        do {
            Int64 wt = mX.waitTurn();
            ASSERTV(WTUB, wt, wt <= WTUB);
            if (veryVerbose) {
                P_(WTUB); P(wt);;
            }
        } while (--numTurns);

        // Turns are taken more slowly than the specified rate

        // `X.lagTime()` does not report negative values, but suppose it did.
        // Call `epsA` the amount of time we've spent doing stuff since the
        // last `waitTurn`.  Then `X.lagTime() == - k_USPS * WT + epsA` at this
        // point.

        // Wait 2.25 times the period time

        int sleepTime = (int) (2.5 * static_cast<double>(k_USPS) * WT);
        bslmt::ThreadUtil::microSleep(sleepTime);

        // At this point.  `X.lagTime() == 1.5 * k_USPS * WT + epsA`.  Take one
        // turn.

        ASSERT(0 == mX.waitTurn());

        // Now, `X.lagTime() == 0.5 * k_USPS * WT + epsA`.  Note that we can't
        // rely on system clocks having a small enough resolution to notice
        // `epsA`.  Verify that lagTime is positive.

        bsls::Types::Int64 lagTime = X.lagTime();
        LOOP_ASSERT(lagTime, 0 < lagTime);

        if (verbose) { P_(sleepTime) P(lagTime); }
      }  break;
      case 1: {
        // --------------------------------------------------------------------
        // BREATHING TEST
        //
        // Concerns:
        //   Exercise the basic functionality of the `bslmt::Turnstile` class.
        //   Ensure that a turnstile can be instantiated and destroyed.  Also
        //   exercise the primary manipulators and accessors.
        //
        // Plan:
        //   Create a `bslmt::Turnstile`, `mX`, with a rate of 1, and a
        //   non-modifiable reference to `mX` named `X`.  Call `waitTurn` on
        //   `mX` and `lagTime` on `X`.  Destroy `mX`.
        //
        // Testing:
        //   Exercise basic functionality
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "BREATHING TEST" << endl
                 << "==============" << endl;
        }

        const double RATE = 1.0;

        Obj        mX(RATE);
        const Obj& X = mX;

        ASSERT(0 <=  X.lagTime());   // (likely) lagging on the first turn
        ASSERT(0 == mX.waitTurn());  // first turn can be taken immediately

      }  break;
      case -1: {
        // --------------------------------------------------------------------
        // COMPARISON OF SLEEP TO TURNSTILE
        //
        // Concerns:
        //   Compare the difference in elapsed time between `sleep` and
        //   `bslmt::Turnstile` implementations of the heartbeat usage example
        //   at various rates.
        //
        // Plan:
        //   Call two functions, `processWithTurnstile` and `processWithSleep`,
        //   with various rates and durations.  Compare the elapsed time
        //   returned by these functions to the expected elapsed time.  Verify
        //   that the drift resulting from calling "sleep" in the
        //   `processWithSleep` function results in a greater difference from
        //   the expected time that the elapsed time returned by the
        //   `bslmt::Turnstile` implementation.
        //
        // Testing:
        //   Comparison of `sleep` to `bslmt::Turnstile`
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "Comparison of `sleep` to `bslmt::Turnstile`" << endl
                 << "==========================================" << endl;
        }

        const struct {
            int    d_line;        // test line number
            double d_rate;        // number of turns per second
            double d_duration;    // duration of test in seconds
        } DATA[] = {
            //Line  Rate  Duration
            //----  ----  --------
            { L_,      2,        1, },
            { L_,      4,        1, },
            { L_,      8,        1, },
            { L_,     10,        1, },
            { L_,     10,        2, },
            { L_,     10,        4, },
            { L_,     10,        8, },
            { L_,    100,        1, },
            { L_,    100,        2, },
            { L_,    100,        4, },
            { L_,    100,        8, },
            { L_,    500,        1, },
            { L_,    500,        2, },
            { L_,    500,        4, },
            { L_,    500,        8, },
            { L_,   1000,        1, },
            { L_,   1000,        2, },
            { L_,   1000,        4, },
            { L_,   1000,        8, },
        };
        const int DATA_SIZE = static_cast<int>(sizeof DATA / sizeof *DATA);

        for (int i = 0; i < DATA_SIZE; ++i) {
            int    LINE     = DATA[i].d_line;
            double RATE     = DATA[i].d_rate;
            double DURATION = DATA[i].d_duration;

            double elapsed1 = 0.0;
            double elapsed2 = 0.0;

            processorWithTurnstile(RATE, DURATION, &elapsed1);
            processorWithSleep    (RATE, DURATION, &elapsed2);

            bsl::printf("Line = %d, Rate = %f, Duration = %f\n"
                        "    elapsed1 = %.6f\n"
                        "    elapsed2 = %.6f\n\n"
                        , LINE, RATE, DURATION
                        , elapsed1, elapsed2);

            LOOP3_ASSERT(LINE, RATE, DURATION, elapsed1 <= elapsed2);
        }
      }  break;
      case -2: {
        // --------------------------------------------------------------------
        // SYSTEM CLOCK CHANGES DO NOT CAUSE HANGS
        //
        // Concerns:
        // 1. Before recent changes to this component, a system clock change
        //    could cause the `bslmt::Turnstile` to appear to hang.
        //
        // Plan:
        // 1. Create a `bslmt::Turnstile` which prints a message once a second,
        //    externally change the time, externally verify the messages do
        //    not stop printing.
        //
        // Testing:
        //   `bslmt::Turnstile` behavior is immune to system clock changes.
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "SYSTEM CLOCK CHANGES DO NOT CAUSE HANGS" << endl
                 << "=======================================" << endl;
        }

        cout << endl
             << endl << "Modify your current system time."
             << endl
             << endl << "A message will be printed every second and if the"
             << endl << "messages stop printing before iteration 300 while"
             << endl << "you are changing the system time there is an issue."
             << endl << "You may use CNTRL-C to exit this test at any time."
             << endl << "The test will begin in three seconds; do not change"
             << endl << "the system time until after you see the first printed"
             << endl << "message."
             << endl;

        bslmt::ThreadUtil::microSleep(3 * k_USPS);

        bslmt::Turnstile turnstile(1.0);
        unsigned count = 0;
        while (count < 300) {
            turnstile.waitTurn();
            ++count;
            cout << "turnstile iteration: " << count << endl;
        }
      }  break;
      default: {
        cerr << "WARNING: CASE `" << test << "' NOT FOUND." << endl;
        testStatus = -1;
      }
    }

    if (testStatus > 0) {
        cerr << "Error, non-zero test status = " << testStatus << "."
             << endl;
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
