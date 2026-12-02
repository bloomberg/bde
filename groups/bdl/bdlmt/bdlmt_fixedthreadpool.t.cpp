// bdlmt_fixedthreadpool.t.cpp                                        -*-C++-*-
#include <bdlmt_fixedthreadpool.h>

#include <bdlm_instancecount.h>
#include <bdlm_metricdescriptor.h>
#include <bdlm_metricsadapter.h>
#include <bdlm_metricsregistry.h>

#include <bdlt_currenttime.h>
#include <bdlt_datetime.h>

#include <bslma_default.h>
#include <bslma_defaultallocatorguard.h>
#include <bslma_testallocator.h>

#include <bslmt_barrier.h>
#include <bslmt_lockguard.h>
#include <bslmt_testutil.h>
#include <bslmt_threadutil.h>
#include <bslmt_throughputbenchmark.h>
#include <bslmt_throughputbenchmarkresult.h>
#include <bslmt_timedcompletionguard.h>

#include <bsls_assert.h>
#include <bsls_asserttest.h>
#include <bsls_atomic.h>
#include <bsls_keyword.h>
#include <bsls_platform.h>
#include <bsls_stopwatch.h>
#include <bsls_systemtime.h>
#include <bsls_timeinterval.h>
#include <bsls_types.h>

#include <bsl_algorithm.h>
#include <bsl_cstddef.h>
#include <bsl_cstdio.h>             // For FILE in usage example
#include <bsl_cstdlib.h>            // for atoi
#include <bsl_cstring.h>
#include <bsl_format.h>
#include <bsl_functional.h>
#include <bsl_iostream.h>
#include <bsl_map.h>
#include <bsl_set.h>
#include <bsl_sstream.h>
#include <bsl_string.h>
#include <bsl_string_view.h>
#include <bsl_vector.h>

#include <bsl_c_signal.h>

// for collecting CPU time
#ifdef BSLS_PLATFORM_OS_WINDOWS
#        include <windows.h>
#else
#        include <sys/resource.h>
#endif

using namespace BloombergLP;
using bsl::cout;
using bsl::cerr;
using bsl::endl;
using bsl::flush;

// ============================================================================
//                             TEST PLAN
// ----------------------------------------------------------------------------
//                              OVERVIEW
// A fixed thread pool maintains a fixed-capacity queue of jobs and dispatches
// them onto a fixed number of threads.  We need to test that the pool can be
// started, stopped, and drained properly, that jobs are enqueued properly,
// blocking when the queue reaches full capacity or returning if only trying to
// enqueue, and that the pool is appropriately busy or idle if no jobs are
// enqueued.  Our testing apparatus consist mostly of jobs whose behavior can
// be controlled from the calling thread via an argument class shared by all
// the threads; for instance, a certain job can be enqueued and waits for a
// condition variable to be signaled, another one waits for a barrier, all of
// which are controlled by the test case.
//
// In addition to positive test cases (run in the nightly builds), a negative
// test case -1 can be run manually to measure performance of enqueuing jobs,
// and test case -3 can be run to reproduce the lost condition signal issue in
// the underlying implementation of condition variable (e.g.,
// https://sourceware.org/bugzilla/show_bug.cgi?id=25847).
//
// [ 3] bdlmt::FixedThreadPool(numThreads, maxNumPendingJobs, *bA);
// [ 3] bdlmt::FixedThreadPool(nT, maxNPJ, mI, *mR, *bA);
// [ 3] bdlmt::FixedThreadPool(attributes, nT, maxNPJ, *bA);
// [ 3] bdlmt::FixedThreadPool(attributes, nT, maxNPJ, mI, *mR, *bA);
// [ 3] ~bdlmt::FixedThreadPool();
// [ 3] int enqueueJob(const bsl::function<void()>& );
// [15] int enqueueJob(bslmf::MovableRef<Job>);
// [ 3] int numThreads() const;
// [ 4] int enqueueJob(FixedThreadPoolJobFunc, void *);
// [ 4] void start();
// [ 4] void stop();
// [ 4] void drain();
// [ 4] void shutdown();
// [ 4] int queueCapacity() const;
// [ 4] int numThreadsStarted() const;
// [ 5] int tryEnqueueJob(FixedThreadPoolJobFunc, void *);
// ----------------------------------------------------------------------------
// [ 2] TESTING HELPER FUNCTIONS
// [ 2] Breathing test
// [ 6] TESTING a job enqueuing other jobs
// [ 8] TESTING SYNCHRONOUS SIGNALS
// [ 9] TESTING CPU consumption of an idle pool.
// [11] Usage examples
// [12] Usage examples
// [16] CONCERN: `start()` failure behavior
// [17] CONCERN: `drain`, `shutdown`, `stop` behavior when `!isStarted()`
// [18] DRQS 167232024: `drain` FAILS TO WAIT FOR ALL JOBS TO FINISH
// [19] CONCERN: POOL OBJECT CAN OUTLIVE USED `MetricsRegistry`
// [20] THREAD NAMES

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

#define ASSERT                   BSLMT_TESTUTIL_ASSERT
#define ASSERTV                  BSLMT_TESTUTIL_ASSERTV

#define GUARD                    BSLMT_TESTUTIL_GUARD

#define Q                        BSLMT_TESTUTIL_Q
#define P                        BSLMT_TESTUTIL_P
#define P_                       BSLMT_TESTUTIL_P_
#define T_                       BSLMT_TESTUTIL_T_
#define L_                       BSLMT_TESTUTIL_L_

#define GUARDED_STREAM(STREAM)   BSLMT_TESTUTIL_GUARDED_STREAM(STREAM)
#define COUT                     BSLMT_TESTUTIL_COUT
#define CERR                     BSLMT_TESTUTIL_CERR

// ============================================================================
//                     NEGATIVE-TEST MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT_SAFE_PASS(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_PASS(EXPR)
#define ASSERT_SAFE_FAIL(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_FAIL(EXPR)
#define ASSERT_PASS(EXPR)      BSLS_ASSERTTEST_ASSERT_PASS(EXPR)
#define ASSERT_FAIL(EXPR)      BSLS_ASSERTTEST_ASSERT_FAIL(EXPR)
#define ASSERT_OPT_PASS(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_PASS(EXPR)
#define ASSERT_OPT_FAIL(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_FAIL(EXPR)

#define ASSERT_SAFE_PASS_RAW(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_PASS_RAW(EXPR)
#define ASSERT_SAFE_FAIL_RAW(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_FAIL_RAW(EXPR)
#define ASSERT_PASS_RAW(EXPR)      BSLS_ASSERTTEST_ASSERT_PASS_RAW(EXPR)
#define ASSERT_FAIL_RAW(EXPR)      BSLS_ASSERTTEST_ASSERT_FAIL_RAW(EXPR)
#define ASSERT_OPT_PASS_RAW(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_PASS_RAW(EXPR)
#define ASSERT_OPT_FAIL_RAW(EXPR)  BSLS_ASSERTTEST_ASSERT_OPT_FAIL_RAW(EXPR)

// ============================================================================
//                   GLOBAL TYPEDEFS/CONSTANTS FOR TESTING
// ----------------------------------------------------------------------------

typedef bdlmt::FixedThreadPool Obj;

const int k_DECISECOND = 100000;  // microseconds in 0.1 seconds

#if defined(BSLS_PLATFORM_OS_WINDOWS) || defined(BSLS_PLATFORM_OS_AIX)
// On Windows, the thread name will only be set if we're running on Windows 10,
// version 1607 or later, otherwise it will be empty. AIX does not support
// thread naming.
static const bool k_threadNameCanBeEmpty = true;
#else
static const bool k_threadNameCanBeEmpty = false;
#endif

// ============================================================================
//                           GLOBAL VARIABLES FOR TESTING
// ----------------------------------------------------------------------------

int test;
int verbose;
int veryVerbose;
int veryVeryVerbose;

// ============================================================================
//                             DEFAULT ALLOCATOR
// ----------------------------------------------------------------------------

bslma::TestAllocator taDefault;

// ============================================================================
//                       GLOBAL CLASSES FOR TESTING
// ----------------------------------------------------------------------------

                         // ========================
                         // class TestMetricsAdapter
                         // ========================

/// This class implements a pure abstract interface for clients and
/// suppliers of metrics adapters.  The implemtation does not register
/// callbacks with any monitoring system, but does track registrations to
/// enable testing of thread-enabled objects metric registration.
class TestMetricsAdapter : public bdlm::MetricsAdapter {

    // DATA
    bsl::vector<bdlm::MetricDescriptor> d_descriptors;
    bsl::set<int>                       d_handles;

  public:
    // CREATORS

    /// Create a `TestMetricsAdapter`.
    TestMetricsAdapter();

    /// Destroy this object.
    ~TestMetricsAdapter() BSLS_KEYWORD_OVERRIDE;

    // MANIPULATORS

    /// Do nothing with the specified `metricsDescriptor` and `callback`.
    /// Return a callback handle that will be verified in
    /// `removeCollectionCallback`.
    CallbackHandle registerCollectionCallback(
                 const bdlm::MetricDescriptor& metricDescriptor,
                 const Callback&               callback) BSLS_KEYWORD_OVERRIDE;

    int removeCollectionCallback(const CallbackHandle& handle)
                                                         BSLS_KEYWORD_OVERRIDE;
        // Do nothing with the specified `handle`.  Assert the supplied
        // `handle` matches what was provided by `registerCollectionCallback`.
        // Return 0.

    /// Return this object to its constructed state.
    void reset();

    // ACCESSORS

    /// Return `true` if the registered descriptors match the ones expected
    /// for the supplied `name` and the provided callback handles were
    /// removed, and `false` otherwise.
    bool verify(const bsl::string& name) const;
};

                         // ------------------------
                         // class TestMetricsAdapter
                         // ------------------------

// CREATORS
TestMetricsAdapter::TestMetricsAdapter()
{
}

TestMetricsAdapter::~TestMetricsAdapter()
{
}

// MANIPULATORS
bdlm::MetricsAdapter::CallbackHandle
                                TestMetricsAdapter::registerCollectionCallback(
                                const bdlm::MetricDescriptor& metricDescriptor,
                                const Callback&               /* callback */)
{
    d_descriptors.push_back(metricDescriptor);

    int h = 7 + static_cast<int>(d_descriptors.size());
    d_handles.insert(h);

    return h;
}

int TestMetricsAdapter::removeCollectionCallback(const CallbackHandle& handle)
{
    d_handles.erase(handle);
    return 0;
}

void TestMetricsAdapter::reset()
{
    d_descriptors.clear();
    d_handles.clear();
}

// ACCESSORS
bool TestMetricsAdapter::verify(const bsl::string& name) const
{
    static bdlm::InstanceCount::Value count = 0;

    ++count;

    ASSERT(d_handles.empty());
    ASSERT(2 == d_descriptors.size());
    ASSERT(d_descriptors[0].metricNamespace()        == "");
    ASSERT(d_descriptors[0].metricName()             == "bde.backlog");
    ASSERT(d_descriptors[0].objectTypeAbbreviation() == "ftp");
    ASSERT(d_descriptors[0].objectTypeName()         ==
                                                      "bdlmt.fixedthreadpool");
    ASSERT(d_descriptors[0].instanceNumber()         == count);
    ASSERT(d_descriptors[0].objectIdentifier()       == name);
    ASSERT(d_descriptors[1].metricNamespace()        == "");
    ASSERT(d_descriptors[1].metricName()             == "bde.usedcapacity");
    ASSERT(d_descriptors[1].objectTypeAbbreviation() == "ftp");
    ASSERT(d_descriptors[1].objectTypeName()         ==
                                                      "bdlmt.fixedthreadpool");
    ASSERT(d_descriptors[1].instanceNumber()         == count);
    ASSERT(d_descriptors[1].objectIdentifier()       == name);

    return d_handles.empty()
        && 2 == d_descriptors.size()
        && d_descriptors[0].metricNamespace()        == ""
        && d_descriptors[0].metricName()             == "bde.backlog"
        && d_descriptors[0].objectTypeAbbreviation() == "ftp"
        && d_descriptors[0].objectTypeName()         == "bdlmt.fixedthreadpool"
        && d_descriptors[0].instanceNumber()         == count
        && d_descriptors[0].objectIdentifier()       == name
        && d_descriptors[1].metricNamespace()        == ""
        && d_descriptors[1].metricName()             == "bde.usedcapacity"
        && d_descriptors[1].objectTypeAbbreviation() == "ftp"
        && d_descriptors[1].objectTypeName()         == "bdlmt.fixedthreadpool"
        && d_descriptors[1].instanceNumber()         == count
        && d_descriptors[1].objectIdentifier()       == name;
}

// ============================================================================
//                 HELPER CLASSES AND FUNCTIONS  FOR TESTING
// ----------------------------------------------------------------------------

/// Return `true` if the specified `name` is the specified `base` followed by
/// `':'` and a decimal index, and `false` otherwise.
bool isIndexedName(bsl::string_view name, const bsl::string_view& base)
{
    if (!name.starts_with(base)) {
        return false;                                                 // RETURN
    }
    name.remove_prefix(base.length());

    if (!name.starts_with(':')) {
        return false;                                                 // RETURN
    }
    name.remove_prefix(1);

    return !name.empty() && bsl::string_view::npos ==
                                name.find_first_not_of("0123456789");
}

namespace THREAD_NAMES_TEST {

/// Check that the name of the current thread is `expectedThreadName` followed
/// by an index, where `expectedThreadName` is the specified `arg`.
void threadNameCheckJob(void *arg)
{
    const char *expectedThreadName = static_cast<const char *>(arg);

    bsl::string name;
    bslmt::ThreadUtil::getThreadName(&name);
#if defined(BSLS_PLATFORM_OS_LINUX) ||  defined(BSLS_PLATFORM_OS_DARWIN) ||   \
    defined(BSLS_PLATFORM_OS_SOLARIS)
    ASSERTV(expectedThreadName, name, isIndexedName(name, expectedThreadName));
#elif defined(BSLS_PLATFORM_OS_WINDOWS)
    // The threadname will only be visible if we're running on Windows 10,
    // version 1607 or later, otherwise it will be empty.

    ASSERTV(expectedThreadName,
            name,
            isIndexedName(name, expectedThreadName) || name.empty());
#else
    // Platform doesn't support thread names.

    ASSERTV(name, name.empty());
#endif
}

}  // close namespace THREAD_NAMES_TEST

/// This function does nothing.
void noop(void *)
{
}

#define STARTPOOL(x) \
    if (0 != x.start()) { \
        cout << "Thread start() failed.  Thread quota exceeded?" \
             << bsl::endl; \
        ASSERT(false); \
        break; } // things are SNAFU

struct TestJobFunctionArgs {
    bslmt::Condition *d_startCond;
    bslmt::Condition *d_stopCond;
    bslmt::Mutex     *d_mutex_p;
    bsls::AtomicInt   d_count;
    bsls::AtomicInt   d_startSig;
    bsls::AtomicInt   d_stopSig;
};

struct TestJobFunctionArgs1 {
    bslmt::Barrier   *d_startBarrier_p;
    bslmt::Barrier   *d_stopBarrier_p;
    bsls::AtomicInt   d_count;
};

#if defined(BSLS_PLATFORM_OS_UNIX)
extern "C" void TestSynchronousSignals(void *)
{
    sigset_t blockedSet;
    sigemptyset(&blockedSet);
    pthread_sigmask(SIG_BLOCK, NULL, &blockedSet);

    // copy this array from .cpp file
    static const int synchronousSignals[] = {
      SIGBUS,
      SIGFPE,
      SIGILL,
      SIGSEGV,
      SIGSYS,
      SIGABRT,
      SIGTRAP,
#ifdef SIGIOT
      SIGIOT
#endif
    };

    int SIZE = sizeof synchronousSignals / sizeof *synchronousSignals;

    for (int i=0; i < SIZE; ++i) {
        ASSERT(sigismember(&blockedSet, synchronousSignals[i]) == 0);
    }

    // Verify that thread pool does not, by mistake, leave ALL the signals
    // unblocked.  Testing for 1 signal should be enough.
#ifndef BSLS_PLATFORM_OS_CYGWIN
    ASSERT(sigismember(&blockedSet, SIGINT) == 1);
#endif

}
#endif

/// This function is used to simulate a thread pool job.  It accepts a
/// pointer to a pointer to a structure containing a mutex and a conditional
/// variable.  The function simply blocks until the conditional variable is
/// signaled.
void testJobFunction1(void *ptr)
{
    TestJobFunctionArgs *args = (TestJobFunctionArgs*)ptr;
    bslmt::LockGuard<bslmt::Mutex> lock(args->d_mutex_p);

    bsl::string threadName;
    bslmt::ThreadUtil::getThreadName(&threadName);

    ASSERTV(threadName,
            (k_threadNameCanBeEmpty && threadName.empty()) ||
                isIndexedName(threadName, "bdl.FixPool") ||
                isIndexedName(threadName, "OtherName"));

    ++args->d_count;
    ++args->d_startSig;
    args->d_startCond->signal();
    while ( !args->d_stopSig ) {
        args->d_stopCond->wait(args->d_mutex_p);
    }
}

extern "C" void *testThreadJobFunction1(void *ptr)
{
    testJobFunction1(ptr);
    return 0;
}

/// This function is used to simulate a thread pool job.  It accepts a
/// pointer to a pointer to a structure containing a mutex and a conditional
/// variable.  The function simply signals that it has started, increments
/// the supplied counter and returns.
void testJobFunction2(void *ptr)
{
    TestJobFunctionArgs *args = (TestJobFunctionArgs*)ptr;
    bslmt::LockGuard<bslmt::Mutex> lock(args->d_mutex_p);
    ++args->d_count;
    ++args->d_startSig;
    args->d_startCond->signal();
}

extern "C" void *testThreadJobFunction2(void *ptr)
{
    testJobFunction2(ptr);
    return 0;
}

/// This function is used to simulate a thread pool job.  It accepts a
/// pointer to a pointer to a structure containing a mutex and a conditional
/// variable.  All the threads calling this function will wait until the
/// main thread invokes the `wait` on a barrier signifying the start of the
/// function.  After that all the threads calling this function will wait
/// until the main thread invokes the `wait` on a barrier signifying the end
/// of the function, if such a barrier is specified.
void testJobFunction3(void *ptr)
{
    TestJobFunctionArgs1 *args = (TestJobFunctionArgs1*)ptr;

    if (args->d_startBarrier_p) {
        args->d_startBarrier_p->wait();
    }
    ++args->d_count;
    if (args->d_stopBarrier_p) {
        args->d_stopBarrier_p->wait();
    }
}

extern "C" void *testThreadJobFunction3(void *ptr)
{
    testJobFunction3(ptr);
    return 0;
}

/// This function is used to simulate a thread pool job.  It accepts an int
/// which controls the time taken by that job.  We let the job compute some
/// quantity (the actually job does not matter, only the time it takes).
/// Here we compute the golden ratio.
double testJobFunction4(const int N)
{
    double result = 1.0;
    for (int i = 0; i < N; ++i) {
        result = 1 / (1 + result);
    }
    return result;
}

/// Return the total CPU time (user and system) consumed by the current
/// process since creation; the CPU time unit is seconds.
static double getCurrentCpuTime()
{
#ifdef BSLS_PLATFORM_OS_WINDOWS
    HANDLE me = GetCurrentProcess();
    FILETIME ct, et, kt, ut; // ct & et are unused.
    ULARGE_INTEGER stime, utime;
    ASSERT(GetProcessTimes(me, &ct, &et, &kt, &ut));
    memcpy(&stime, &kt, sizeof(stime)); // avoids memory alignment issues.
    memcpy(&utime, &ut, sizeof(utime));
    return (double)((long double)((__int64)utime.QuadPart +
                                  (__int64)stime.QuadPart)
                                 /1000000000.0L);
#else
    struct rusage ru;

    ASSERT(getrusage(RUSAGE_SELF, &ru) >= 0);
    return (double)ru.ru_utime.tv_sec +
               (double)ru.ru_utime.tv_usec/1000000.0 +
           (double)ru.ru_stime.tv_sec +
           (double)ru.ru_stime.tv_usec/1000000.0;
#endif
}

static bdlmt::FixedThreadPool *s_performanceTestPool_p;
static bsls::Types::Int64      s_performanceTestPoolBusyWork;

void performanceTestInitialize(bool)
{
    s_performanceTestPool_p->start();
}

void performanceTestShutdown(bool)
{
    s_performanceTestPool_p->shutdown();
}

void performanceTestCleanup(bool)
{
}

void performanceTestJob()
{
    bslmt::ThroughputBenchmark::busyWork(s_performanceTestPoolBusyWork);
}

void performanceTestPush(int)
{
    s_performanceTestPool_p->enqueueJob(&performanceTestJob);
}

void performanceTest(FILE       *outputFile,
                     const char *scenarioName,
                     int         numPush,
                     int         numPool,
                     int         busyPush,
                     int         busyPool)
{
    s_performanceTestPool_p       = new bdlmt::FixedThreadPool(numPool, 512);
    s_performanceTestPoolBusyWork = busyPool;

    bslmt::ThroughputBenchmark bench;

    int id = bench.addThreadGroup(performanceTestPush, numPush, busyPush);

    bslmt::ThroughputBenchmarkResult result;
    bench.execute(&result,
                  10,
                  101,
                  performanceTestInitialize,
                  performanceTestShutdown,
                  performanceTestCleanup);

    bsl::vector<double> percentiles(11);
    result.getPercentiles(&percentiles, id);

    bsl::ostringstream ss;
    ss << scenarioName;
    for (bsl::size_t i = 0; i < percentiles.size(); ++i) {
        ss << ',' << static_cast<int>(percentiles[i]);
    }

    fprintf(outputFile, "%s\n", ss.str().c_str());
    fflush(outputFile);

    delete s_performanceTestPool_p;
    s_performanceTestPool_p = 0;
}

void testJobRecordNowMicroseconds(bsls::AtomicInt64 *now)
{
    *now = bsls::SystemTime::nowMonotonicClock().totalMicroseconds();
}

extern "C" void *logActivity(void *)
{
    while (1) {
        bsl::cout << "***  " << bdlt::CurrentTime::local() << bsl::endl;
        bslmt::ThreadUtil::microSleep(k_DECISECOND * 600 * 5);
    }

    return 0;
}

// ============================================================================
//                               USAGE EXAMPLE
// ----------------------------------------------------------------------------
#define SEARCH_THREADS     10
#define SEARCH_QUEUE_CAPACITY  50

struct myFastSearchJobInfo {
    const bsl::string        *d_word_p;    // word to search for
    const bsl::string        *d_path_p;    // path of the file to search
    bslmt::Mutex             *d_mutex_p;   // mutex to control access the
                                           // result file list.
    bsl::vector<bsl::string> *d_outList_p; // list of matching files
};

extern "C" {

/// Thread function, take arguments from the specified `arg`.
static void myFastSearchJob(void *arg)
{
    FILE *file;
    myFastSearchJobInfo *job =  (myFastSearchJobInfo*)arg;

    file = fopen(job->d_path_p->c_str(), "r");

    if (file) {
     char  buffer[1024];
     bsl::size_t nread;
     bsl::size_t wordLen = job->d_word_p->length();
     const char *word = job->d_word_p->c_str();

     nread = fread( buffer, 1, sizeof(buffer)-1, file );
     while ( nread >= wordLen ) {
         buffer[nread] = 0;
         if (strstr(buffer, word)) {
             bslmt::LockGuard<bslmt::Mutex> lock(job->d_mutex_p);
             job->d_outList_p->push_back(*job->d_path_p);
             break;

         }
         memcpy( buffer, &buffer[nread-wordLen-1], wordLen-1 );
         nread = fread(buffer+wordLen-1, 1, sizeof(buffer)-wordLen, file);
     }
     fclose(file);
    }
}

}

/// Simultaneously search the files in the specified `fileList` for the
/// specified `word, accumulated in the specified `outFileList' the names of
/// those files containing `word`.
static void myFastSearch(const bsl::string&              word,
                         const bsl::vector<bsl::string>& fileList,
                         bsl::vector<bsl::string>&       outFileList)
{
    bslmt::Mutex            mutex;
    bslmt::ThreadAttributes defaultAttributes;
    bdlmt::FixedThreadPool  pool(defaultAttributes,
                                 SEARCH_THREADS,
                                 SEARCH_QUEUE_CAPACITY);

    if (0 != pool.start()) {
        cout << "Thread start() failed.  Thread quota exceeded?" << endl;
        ASSERT(false);
        return; // things are SNAFU                                   // RETURN
    }

    bsl::size_t count = fileList.size();
    myFastSearchJobInfo  *jobInfoArray = new myFastSearchJobInfo[count];

    for (unsigned i=0; i<count; ++i) {
        myFastSearchJobInfo &job = jobInfoArray[i];
        job.d_word_p    = &word;
        job.d_path_p    = &fileList[i];
        job.d_mutex_p   = &mutex;
        job.d_outList_p = &outFileList;
        pool.enqueueJob(myFastSearchJob, &job);
    }
    pool.drain();
    delete[] jobInfoArray;
}
//
// Usage Example 2
//
static void myFastFunctorSearchJob(myFastSearchJobInfo *job)
{
    FILE *file;

    file = fopen(job->d_path_p->c_str(), "r");

    if (file) {
        char  buffer[1024];
        bsl::size_t  nread;
        bsl::size_t  wordLen = job->d_word_p->length();
        const char  *word = job->d_word_p->c_str();

        nread = fread( buffer, 1, sizeof(buffer)-1, file );
        while ( nread >= wordLen ) {
            buffer[nread] = 0;
            if (strstr(buffer, word)) {
                bslmt::LockGuard<bslmt::Mutex> lock(job->d_mutex_p);
                job->d_outList_p->push_back(*job->d_path_p);
                break;

            }
            memcpy( buffer, &buffer[nread-wordLen-1], wordLen-1 );
            nread = fread(buffer+wordLen-1, 1, sizeof(buffer)-wordLen, file);
        }
        fclose(file);
    }
}

/// Simultaneously search the files in the specified `fileList` for the
/// specified `word, accumulated in the specified `outFileList' the names of
/// those files containing `word`.
static void myFastFunctorSearch(const bsl::string&              word,
                                const bsl::vector<bsl::string>& fileList,
                                bsl::vector<bsl::string>&       outFileList)
{
    bslmt::Mutex            mutex;
    bslmt::ThreadAttributes defaultAttributes;
    bdlmt::FixedThreadPool  pool(defaultAttributes,
                                 SEARCH_THREADS,
                                 SEARCH_QUEUE_CAPACITY);

    if (0 != pool.start()) {
        cout << "Thread start() failed.  Thread quota exceeded?"
             << bsl::endl;
        ASSERT(false);
        return; // things are SNAFU                                   // RETURN
    }

    bsl::size_t count = fileList.size();
    myFastSearchJobInfo  *jobInfoArray = new myFastSearchJobInfo[count];

    for (unsigned i=0; i<count; ++i) {
        myFastSearchJobInfo &job = jobInfoArray[i];
        job.d_word_p    = &word;
        job.d_path_p    = &fileList[i];
        job.d_mutex_p   = &mutex;
        job.d_outList_p = &outFileList;

        bsl::function<void()> jobHandle =
                           bdlf::BindUtil::bind(&myFastFunctorSearchJob, &job);
        pool.enqueueJob(jobHandle);
    }
    pool.drain();
    delete[] jobInfoArray;
}

// ============================================================================
//                         USAGE CASE RELATED ENTITIES
// ----------------------------------------------------------------------------

namespace FIXEDTHREADPOOL_USAGE {

                           // ===================
                           // CopyCountingFunctor
                           // ===================

class CopyCountingFunctor {
  private:
    // DATA
    int *d_counter_p; // Pointer to the counter of copy-constructions

  public:
    // CREATORS

    /// Create a new `CopyCountingFunctor` object that has the specified
    /// `counter`, and set the counter to 0.
    explicit CopyCountingFunctor(int *counter);

    /// Create a new `CopyCountingFunctor` object that has the same counter
    /// as the specified `other`; and also increase the counter by one.
    CopyCountingFunctor(const CopyCountingFunctor& other);

    /// Create a new `CopyCountingFunctor` object that has the same counter
    /// as the specified `other`.
    CopyCountingFunctor(bslmf::MovableRef<CopyCountingFunctor> other);

    // MANIPULATORS

    /// Overwrite this object that has the same counter as the specified
    /// `other`; and also increase that counter by one.
    CopyCountingFunctor& operator=(const CopyCountingFunctor& other);

    /// Overwrite this object that has the same counter as the specified
    /// `other`.
    CopyCountingFunctor& operator=(
                                 bslmf::MovableRef<CopyCountingFunctor> other);

    // ACCESSORS

    /// Do noting.
    void operator()();
};

                           // -------------------
                           // CopyCountingFunctor
                           // -------------------

// CREATORS
CopyCountingFunctor::CopyCountingFunctor(int *counter)
: d_counter_p(counter)
{
    *d_counter_p = 0;
}

CopyCountingFunctor::CopyCountingFunctor(const CopyCountingFunctor& other)
: d_counter_p(other.d_counter_p)
{
    ++*d_counter_p;
}

CopyCountingFunctor::CopyCountingFunctor(
                                  bslmf::MovableRef<CopyCountingFunctor> other)
: d_counter_p(static_cast<CopyCountingFunctor&>(other).d_counter_p)
{
}

// MANIPULATORS
CopyCountingFunctor& CopyCountingFunctor::operator=(
                                              const CopyCountingFunctor& other)
{
    d_counter_p = other.d_counter_p;
    ++*d_counter_p;
    return *this;
}

CopyCountingFunctor& CopyCountingFunctor::operator=(
                                  bslmf::MovableRef<CopyCountingFunctor> other)
{
    d_counter_p = static_cast<CopyCountingFunctor&>(other).d_counter_p;
    return *this;
}

// ACCESSORS
void CopyCountingFunctor::operator()()
{
}

}  // close namespace FIXEDTHREADPOOL_USAGE

// ============================================================================
//                         CASE 14 RELATED ENTITIES
// ----------------------------------------------------------------------------

namespace FIXEDTHREADPOOL_CASE_14 {

/// Invoke a set of operations operations synchronously.
class ConcurrencyTest {

    // DATA
    bdlmt::FixedThreadPool  d_pool;
    bslmt::Barrier          d_barrier;
    bslma::Allocator       *d_allocator_p;

    // PRIVATE MANIPULATORS

    /// Execute a single test.
    void execute();

    ConcurrencyTest(const ConcurrencyTest&);             // unimplemented
    ConcurrencyTest& operator=(const ConcurrencyTest&);  // unimplemented

  public:
    // CREATORS
    ConcurrencyTest(int numThreads, bslma::Allocator *basicAllocator)
    : d_pool(numThreads, 1000, basicAllocator)
    , d_barrier(numThreads)
    , d_allocator_p(basicAllocator)
    {
        d_pool.start();
    }

    /// Destroy this object.
    ~ConcurrencyTest() {}

    //  MANIPULATORS

    /// Run the test.
    void runTest();
};

void ConcurrencyTest::execute()
{
    d_barrier.wait();
}

void ConcurrencyTest::runTest()
{
    bsl::function<void()> job =
                         bdlf::BindUtil::bind(&ConcurrencyTest::execute, this);
    for (int i = 0; i < d_pool.numThreads(); ++i) {
        d_pool.enqueueJob(job);
    }
    d_pool.drain();
}

}  // close namespace FIXEDTHREADPOOL_CASE_14

// ============================================================================
//                         CASE 11 RELATED ENTITIES
// ----------------------------------------------------------------------------

namespace FIXEDTHREADPOOL_CASE_11 {

enum {
    NUM_THREADPOOLS = 8,
    THREADPOOL_QUEUE_SIZE = 20
};

bdlmt::FixedThreadPool *threadPools[NUM_THREADPOOLS];
bsls::AtomicInt64       numFertileRabbits(0);

struct EnqueueRabbit {
    bool d_fertile;
    int d_poolIdx;

    EnqueueRabbit(bool fertile, int poolIdx) {
        d_fertile = fertile;
        d_poolIdx = poolIdx;
    }

    void operator()() {
        if (d_fertile) {
            int poolIdx = d_poolIdx ^ 1;
            EnqueueRabbit inFertile(0, poolIdx);

            ++numFertileRabbits;

            for (int i = 4; i > 0; --i) {
                threadPools[poolIdx]->enqueueJob(inFertile);
            }
            threadPools[poolIdx]->enqueueJob(EnqueueRabbit(1, poolIdx));
        }
    }
};

struct TryEnqueueRabbit {
    bool d_fertile;
    int d_poolIdx;

    TryEnqueueRabbit(bool fertile, int poolIdx) {
        d_fertile = fertile;
        d_poolIdx = poolIdx;
    }

    void operator()() {
        if (d_fertile) {
            int poolIdx = d_poolIdx ^ 1;
            TryEnqueueRabbit inFertile(0, poolIdx);

            ++numFertileRabbits;

            for (int i = 4; i > 0; --i) {
                threadPools[poolIdx]->tryEnqueueJob(inFertile);
            }
            threadPools[poolIdx]->tryEnqueueJob(TryEnqueueRabbit(1, poolIdx));
        }
    }
};

struct Delay {
    bslmt::Barrier *d_barrier_p;

    Delay(bslmt::Barrier *barrier) : d_barrier_p(barrier) {}

    void operator()() {
        d_barrier_p->wait();
        bslmt::ThreadUtil::microSleep(1000);
    }
};

}  // close namespace FIXEDTHREADPOOL_CASE_11

// ============================================================================
//                         CASE 10 RELATED ENTITIES
// ----------------------------------------------------------------------------

void testJobFunction9_2(bslmt::Barrier *barrier)
{
    barrier->wait();
}

class Test9Object {
    Obj *d_threadPool_p;
    bslmt::Barrier *d_barrier_p;

  private:
    Test9Object(const Test9Object&);
    Test9Object& operator=(const Test9Object&);

  public:
    Test9Object(bslmt::Barrier *barrier_p, Obj *threadPool_p);
    ~Test9Object();
};

Test9Object::Test9Object(bslmt::Barrier *barrier_p, Obj *threadPool_p)
: d_threadPool_p(threadPool_p)
, d_barrier_p(barrier_p)
{
}

Test9Object::~Test9Object()
{
    bsl::function<void()> job =
                        bdlf::BindUtil::bind(&testJobFunction9_2, d_barrier_p);
    ASSERT(0 == d_threadPool_p->enqueueJob(job));
}

extern "C" {
    void testJobFunction9(void *ptr)
    {
        Test9Object *p = (Test9Object*)ptr;
        delete p;
    }
}

// ============================================================================
//                          CASE 6 RELATED ENTITIES
// ----------------------------------------------------------------------------
enum {
    DEPTH_LIMIT = 10,
    THREADS     = 10,
    QUEUE_CAPACITY  = 100 // must be greater than or equal to DEPTH_LIMIT
};

Obj *xP;
bslmt::Barrier barrier(DEPTH_LIMIT + 1);  // to ensure that all the threads
                                          // have started

bsls::AtomicInt depthCounter;

extern "C" {

/// This function is used to simulate a thread pool job.  It enqueues itself
/// in the pool if the depth limit is not reached.
void testJobFunction5(void *)
{
    ASSERT(depthCounter >= 0);
    ASSERT(depthCounter <= DEPTH_LIMIT);
    if (++depthCounter != DEPTH_LIMIT)
        xP->enqueueJob(&testJobFunction5, NULL);

    barrier.wait();
}

}

// ============================================================================
//                               MAIN PROGRAM
// ----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    // TBD: create additional tests as follows
    /*
       -------------------------
       The original implementation of 'shutdown' and 'stop' had a race
       condition where an inconsistent set of items is removed/processed.
       Reproduce this race condition in the old implementations and demonstrate
       that it has been fix by the new implementation.
       Test plan:
       Create a large enough set of functors that must be executed in
       in a contiguous block without skipping any.  Start pushing these
       functors into the thread pool.  At the same time 'shutdown'/'stop' the
       pool.  Verify that no functors have been skipped.
       -------------------------
    */
    test = argc > 1 ? atoi(argv[1]) : 0;
    verbose = argc > 2 ? (atoi(argv[2]) ? atoi(argv[2]) : 1) : 0;
    veryVerbose = argc > 3;
    veryVeryVerbose = argc > 4;

    // access the metrics registry default instance before assign the global
    // allocator
    bdlm::MetricsRegistry::defaultInstance();

    bslma::DefaultAllocatorGuard guard(&taDefault);
    bslma::TestAllocator  testAllocator(veryVeryVerbose);

    bslma::TestAllocator  globalAllocator;
    bslma::Default::setGlobalAllocator(&globalAllocator);

    cout << "TEST " << __FILE__ << " CASE " << test << endl;

    bslmt::TimedCompletionGuard completionGuard(&taDefault);
    ASSERT(0 == completionGuard.guard(bsls::TimeInterval(90, 0),
                                      bsl::format("case {}", test)));

    switch (test) { case 0:  // case 0 is always the first case
      case 20: {
        // --------------------------------------------------------------------
        // TESTING THREAD NAMES
        //
        // Concerns:
        // 1. On platforms that support thread names, the thread name is set
        //    correctly.
        //
        // Plan:
        // 1. Verify when `threadAttributes.threadName()` and `threadPoolName`
        //    are empty, the global default is used.
        //
        // 2. Verify when `threadAttributes.threadName()` is empty and
        //    `threadPoolName` is specified, `threadPoolName` is used.
        //
        // 3. Verify when `threadAttributes.threadName()` is specified, it is
        //    used.
        //
        // Testing:
        //   THREAD NAMES
        // --------------------------------------------------------------------

        if (verbose) cout << "TESTING THREAD NAMES\n"
                             "====================\n";

        namespace TC = THREAD_NAMES_TEST;

        const int k_NUM_THREADS =  5;
        const int k_MAX_PENDING = 10;

        char defaultThreadName[]     = { "bdl.FixPool" };
        char constructorThreadName[] = { "name" };
        char nonDefaultThreadName[]  = { "bow wow" };

        if (verbose) cout << "Check default thread name\n";
        {
            Obj mX(k_NUM_THREADS,
                   k_MAX_PENDING,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, defaultThreadName);
            }

            mX.stop();
        }
        {
            Obj mX(k_NUM_THREADS,
                   k_MAX_PENDING,
                   "",
                   0,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, defaultThreadName);
            }

            mX.stop();
        }
        {
            bslmt::ThreadAttributes attr;
            ASSERT(attr.threadName().empty());
            Obj mX(attr,
                   k_NUM_THREADS,
                   k_MAX_PENDING,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, defaultThreadName);
            }

            mX.stop();
        }
        {
            bslmt::ThreadAttributes attr;
            ASSERT(attr.threadName().empty());
            Obj mX(attr,
                   k_NUM_THREADS,
                   k_MAX_PENDING,
                   "",
                   0,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, defaultThreadName);
            }

            mX.stop();
        }

        if (verbose) cout << "Check thread name set in constructor argument\n";
        {
            Obj mX(k_NUM_THREADS,
                   k_MAX_PENDING,
                   constructorThreadName,
                   0,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, constructorThreadName);
            }

            mX.stop();
        }
        {
            bslmt::ThreadAttributes attr;
            ASSERT(attr.threadName().empty());
            Obj mX(attr,
                   k_NUM_THREADS,
                   k_MAX_PENDING,
                   constructorThreadName,
                   0,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, constructorThreadName);
            }

            mX.stop();
        }

        if (verbose) cout << "Check thread name set in attributes\n";
        {
            bslmt::ThreadAttributes attr;
            attr.setThreadName(nonDefaultThreadName);
            Obj mX(attr,
                   k_NUM_THREADS,
                   k_MAX_PENDING,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, nonDefaultThreadName);
            }

            mX.stop();
        }
        {
            bslmt::ThreadAttributes attr;
            attr.setThreadName(nonDefaultThreadName);
            Obj mX(attr,
                   k_NUM_THREADS,
                   k_MAX_PENDING,
                   constructorThreadName,
                   0,
                   &testAllocator);

            mX.start();

            for (int ii = 0; ii < 10; ++ii) {
                mX.enqueueJob(&TC::threadNameCheckJob, nonDefaultThreadName);
            }

            mX.stop();
        }
      } break;
      case 19: {
        // --------------------------------------------------------------------
        // TESTING CONCERN: POOL OBJECT CAN OUTLIVE USED `MetricsRegistry`
        //
        // Concerns:
        // 1. `MetricsRegistry` object passed during construction can end its
        //    lifetime before the pool's destructor is called without causing
        //    segfault or any other use-after-free issue.  See DRQS 173705664
        //    and DRQS 174980848 for more details.
        //
        // Plan:
        // 1. Create a `MetricsRegistry` object on a free store and pass it to
        //    the constructed pool.  Delete the `MetricsRegistry` object.  The
        //    pool destruction mustn't cause core dumps or other similar
        //    issues.
        //
        // Testing:
        //   CONCERN: POOL OBJECT CAN OUTLIVE USED `MetricsRegistry`
        // --------------------------------------------------------------------
        if (verbose) cout <<
            "\nTESTING CONCERN: POOL OBJECT CAN OUTLIVE USED `MetricsRegistry`"
            "\n==============================================================="
            << endl;

        bdlm::MetricsRegistry *metricsRegistry =
                                     new bdlm::MetricsRegistry(&testAllocator);
        Obj pool(2, 4, "metricsIdentifier", metricsRegistry, &testAllocator);

        // Prematurely kill the registry
        delete metricsRegistry;
        // `pool` outlives the `MetricsRegistry` object w/o segfault
      } break;
      case 18: {
        // --------------------------------------------------------------------
        // DRQS 167232024: `drain` FAILS TO WAIT FOR ALL JOBS TO FINISH
        //
        // Concerns:
        // 1. When a thread enqueues some jobs and then invokes `drain`, there
        //    are no pending jobs.
        //
        // Plan:
        // 1. Verify `0 == numPendingJobs` after enqueuing a few jobs and
        //    invoking `drain`.
        //
        // Testing:
        //   DRQS 167232024: `drain` FAILS TO WAIT FOR ALL JOBS TO FINISH
        // --------------------------------------------------------------------

        if (verbose) {
            cout
              << "DRQS 167232024: `drain` FAILS TO WAIT FOR ALL JOBS TO FINISH"
              << endl
              << "============================================================"
              << endl;
        }

        Obj mX(4, 4);  const Obj& X = mX;

        mX.start();


        // Run for 10000 iterations or 3 seconds.

        int                completed = 0;
        bsls::TimeInterval start     = bsls::SystemTime::nowMonotonicClock();
        bsls::TimeInterval now       = start;

        while (completed < 10000 && now - start < bsls::TimeInterval(3, 0)) {
            ASSERT(0 == mX.enqueueJob(noop, 0));
            ASSERT(0 == mX.enqueueJob(noop, 0));
            ASSERT(0 == mX.enqueueJob(noop, 0));

            mX.drain();

            ASSERT(0 == X.numPendingJobs());

            ++completed;

            now = bsls::SystemTime::nowMonotonicClock();
        }
      } break;
      case 17: {
        // --------------------------------------------------------------------
        // `drain`, `shutdown`, `stop` BEHAVIOR WHEN `!isStarted()`
        //   When the thread pool is not started, the methods `drain`,
        //   `shutdown`, and `stop` do nothing.
        //
        // Concerns:
        // 1. If the thread pool is not started, the methods `drain`, `stop`,
        //    and `shutdown` do nothing.
        //
        // Plan:
        // 1. Construct a `bdlmt::FixedThreadPool`, enable enqueueing, enqueue
        //    a job, and invoke `drain`.  Use a watchdog thread to ensure the
        //    invoking thread returns timely.  Verify the enqueued job was not
        //    removed and the thread pool `isEnabled()`.
        //
        // 2. Construct a `bdlmt::FixedThreadPool`, enable enqueueing, enqueue
        //    a job, and invoke `shutdown`.  Verify the enqueued job was not
        //    removed and the thread pool `isEnabled()`.
        //
        // 3. Construct a `bdlmt::FixedThreadPool`, enable enqueueing, enqueue
        //    a job, and invoke `stop`.  Verify the enqueued job was not
        //    removed and the thread pool `isEnabled()`.
        //
        // Testing:
        //   CONCERN: `drain`, `shutdown`, `stop` behavior when `!isStarted()`
        // --------------------------------------------------------------------

        if (verbose) {
    // -----^
    cout << endl
         << "`drain`, `shutdown`, `stop` BEHAVIOR WHEN `!isStarted()`" << endl
         << "========================================================" << endl;
    // -----v
        }

        if (verbose) cout << "Testing `drain`." << endl;
        {
            ASSERT(0 == completionGuard.updateText(bsl::format(
                                                            "case {}, line {}",
                                                            test,
                                                            __LINE__)));

            Obj mX(4, 4);  const Obj& X = mX;

            mX.enable();

            ASSERT(0 == mX.enqueueJob(noop, 0));

            mX.drain();

            ASSERT(1 == mX.numPendingJobs());
            ASSERT(X.isEnabled());
        }

        if (verbose) cout << "Testing `shutdown`." << endl;
        {
            ASSERT(0 == completionGuard.updateText(bsl::format(
                                                            "case {}, line {}",
                                                            test,
                                                            __LINE__)));

            Obj mX(4, 4);  const Obj& X = mX;

            mX.enable();

            ASSERT(0 == mX.enqueueJob(noop, 0));

            mX.shutdown();

            ASSERT(1 == mX.numPendingJobs());
            ASSERT(X.isEnabled());
        }

        if (verbose) cout << "Testing `stop`." << endl;
        {
            ASSERT(0 == completionGuard.updateText(bsl::format(
                                                            "case {}, line {}",
                                                            test,
                                                            __LINE__)));

            Obj mX(4, 4);  const Obj& X = mX;

            mX.enable();

            ASSERT(0 == mX.enqueueJob(noop, 0));

            mX.stop();

            ASSERT(1 == mX.numPendingJobs());
            ASSERT(X.isEnabled());
        }
      } break;
      case 16: {
        // --------------------------------------------------------------------
        // `start` FAILURE BEHAVIOR
        //   If the `start` method fails, the thread pool should behave as
        //   expected.
        //
        // Concerns:
        // 1. If the thread start function fails, the `start` method returns,
        //    all pool threads are joined, and the method's return value
        //    indicates failure.
        //
        // Plan:
        // 1. Construct a `bdlmt::FixedThreadPool` with an unsatisfiable number
        //    of threads.  Start the pool and verify `0 != start()`.  Use a
        //    watchdog thread to ensure the test completes timely.
        //
        // Testing:
        //   CONCERN: `start()` failure behavior
        // --------------------------------------------------------------------

        if (verbose) cout << endl
                          << "`start` FAILURE BEHAVIOR" << endl
                          << "========================" << endl;

        const int k_NUM_THREADS = 100;
        const int k_CAPACITY    = 32;

        // force failure at 10th ThreadUtil::create() call
        bslmt::ThreadUtil::setThreadLimit(10);

        bdlmt::FixedThreadPool mX(k_NUM_THREADS, k_CAPACITY);

        ASSERT(0 != mX.start());

        // disable the limit in case we haven't reached it but something else
        // has failed
        bslmt::ThreadUtil::setThreadLimit(0);
      } break;
      case 15: {
        // --------------------------------------------------------------------
        // TESTING MOVING ENQUEUEJOB
        //
        // Concerns:
        // 1. Explicit move moves
        // 2. rvalue/temporary is moved from in C++11 mode
        //
        // Plan:
        // 1. Create a thread pool of size 3.
        // 2. enqueue one job using explicit move
        // 3. tryEnqueue one job using explicit move
        // 4. enqueue an implicit rvalue reference (temporary) in C++11 mode
        // 5. tryEnqueue an implicit rvalue reference (temporary) in C++11 mode
        //
        // Testing:
        //   int enqueueJob(bslmf::MovableRef<Job>);
        // --------------------------------------------------------------------

        if (verbose) cout << "TESTING MOVING ENQUEUEJOB\n"
                          << "=========================" << endl ;

        enum {
#ifdef BSLMF_MOVABLEREF_USES_RVALUE_REFERENCES
            NUM_THREADS = 4
#else
            NUM_THREADS = 2
#endif
        };

        bdlmt::FixedThreadPool mX(NUM_THREADS, NUM_THREADS);
        mX.enable();

        using namespace FIXEDTHREADPOOL_USAGE;

        int counter = 0;

        CopyCountingFunctor f(&counter);

        ASSERTV(counter, 0 == counter);

        Obj::Job job(f);

        ASSERTV(counter, counter > 0);

        const int buildCopyCounter = counter;
        (void)buildCopyCounter;

        counter = 0;

        ASSERT(0 == mX.enqueueJob(bslmf::MovableRefUtil::move(job)));

        ASSERTV(counter, 0 == counter);

        Obj::Job job2(f);
        counter = 0;

        ASSERT(0 == mX.tryEnqueueJob(bslmf::MovableRefUtil::move(job2)));

        ASSERTV(counter, 0 == counter);

#ifdef BSLMF_MOVABLEREF_USES_RVALUE_REFERENCES
        // Moving of rvalues are only supported in C++11 mode.

        ASSERT(0 == mX.enqueueJob(Obj::Job(f)));

        ASSERTV(buildCopyCounter, counter,
                buildCopyCounter == counter);
        counter = 0;

        ASSERT(0 == mX.tryEnqueueJob(Obj::Job(f)));

        ASSERTV(buildCopyCounter, counter,
                buildCopyCounter == counter);
#endif
      } break;
      case 14: {
        // --------------------------------------------------------------------
        // TEST CASE FOR WINDOWS TEST FAILURE
        //   This test case was created for a windows failure that occurred on
        //   8/17.  This essentially recreates the use of
        //   `bdlmt_fixedthreadpool` in the `balm` test drivers.
        //
        // Plan:
        // --------------------------------------------------------------------

        if (verbose) cout << "Check windows test failure\n"
                          << "==========================" << endl;

        using namespace FIXEDTHREADPOOL_CASE_14;

        bslma::TestAllocator defaultAllocator;
        bslma::DefaultAllocatorGuard guard(&defaultAllocator);

        bslma::TestAllocator testAllocator;
        for (int numThreads = 1; numThreads < 12; ++numThreads) {
            ConcurrencyTest tester(numThreads, &defaultAllocator);
            tester.runTest();
        }
      } break;
      case 13: {
        // --------------------------------------------------------------------
        // TESTING RACE CONDITION BETWEEN SHUTDOWN AND ENQUEUE
        //   There was a race condition between shutdown and enqueue that
        //   resulted in a residue of jobs being left in the queue after
        //   shutdown.
        //
        // Plan:
        //   If the race condition exists, reproduce it.  Otherwise, verify
        //   that it has been eliminated.
        //
        //   Start a bunch of single-threaded thread pools, several pairs of
        //   them, actually.  Submit `rabbit` jobs, that submit jobs like
        //   themselves to the adjacent thread pools.  Once the rabbits are
        //   reproducing amongst the thread pools, shut them all down, then
        //   test the thread pools to see if any residual jobs were left in
        //   any of the thread pools.  Repeat the process.
        // --------------------------------------------------------------------

        if (verbose) cout << "Check for race condition in shutdown().\n"
                          << "=======================================" << endl;

        using namespace FIXEDTHREADPOOL_CASE_11;

        memset(threadPools, 0, sizeof(threadPools));

        for (int i = 0; i < NUM_THREADPOOLS; ++i) {
            threadPools[i] = new bdlmt::FixedThreadPool(1,
                                                        THREADPOOL_QUEUE_SIZE);
        }

        bslmt::Barrier barrier(2);

        enum {
            NUM_ITERATIONS = 5,
            NUM_ITERATIONS_PER_LINE = 5,
            NUM_ITERATIONS_PER_DOT = 1
        };

        // Each iteration starts and joins `NUM_THREADPOOLS` threads while the
        // rabbits keep the other threads busy, which can be very slow on
        // heavily loaded hosts, so allow this case more time than the default
        // and stop each of the two loops below once `k_MAX_DURATION` has
        // elapsed.

        ASSERT(0 == completionGuard.guard(bsls::TimeInterval(270, 0),
                                          bsl::format("case {}", test)));

        const bsls::TimeInterval k_MAX_DURATION(60.0);

        bsls::TimeInterval start = bsls::SystemTime::nowMonotonicClock();

        if (verbose) cout << "Enqueue: " << NUM_ITERATIONS <<
                                                    " iterations." << flush;
        for (int jj = 0;
             jj < NUM_ITERATIONS &&
                 (0 == jj || bsls::SystemTime::nowMonotonicClock() - start <
                                                              k_MAX_DURATION);
             ++jj) {
            if (verbose && 0 == jj % NUM_ITERATIONS_PER_LINE)
                                             cout << "\n  " << flush;

            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                ASSERT(0 == threadPools[i]->start());
            }

            bsls::Types::Int64 pauseUntil =
                                           numFertileRabbits + NUM_THREADPOOLS;

            for (int i = 0; i < NUM_THREADPOOLS; i += 2) {
                int sts = threadPools[i]->enqueueJob(EnqueueRabbit(true, i));
                ASSERT(0 == sts);
            }

            do {
                bslmt::ThreadUtil::yield();
            } while (numFertileRabbits < pauseUntil);

            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                // Create a temporal gap in `shutdown` between the underlying
                // queue being disabled and the threadpool's threads being
                // joined to allow in-progress enqueues from other threadpools
                // to complete.

                threadPools[i]->enqueueJob(Delay(&barrier));
                barrier.wait();

                threadPools[i]->shutdown();
                ASSERT(0 == threadPools[i]->numPendingJobs());
            }
            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                if (0 != threadPools[i]->numPendingJobs()) {
                    delete threadPools[i];
                    threadPools[i] = new bdlmt::FixedThreadPool(
                                                        1,
                                                        THREADPOOL_QUEUE_SIZE);
                }
            }

            if (verbose && 0 == (jj + 1) % NUM_ITERATIONS_PER_DOT)
                                                          cout << "." << flush;
        }

        start = bsls::SystemTime::nowMonotonicClock();

        if (verbose) cout << "\nTryEnqueue: " << NUM_ITERATIONS <<
                                                    " iterations." << flush;
        for (int jj = 0;
             jj < NUM_ITERATIONS &&
                 (0 == jj || bsls::SystemTime::nowMonotonicClock() - start <
                                                              k_MAX_DURATION);
             ++jj) {
            if (verbose && 0 == jj % NUM_ITERATIONS_PER_LINE)
                                             cout << "\n  " << flush;

            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                ASSERT(0 == threadPools[i]->start());
            }

            bsls::Types::Int64 pauseUntil =
                                           numFertileRabbits + NUM_THREADPOOLS;

            for (int i = 0; i < NUM_THREADPOOLS; i += 2) {
                int sts = threadPools[i]->tryEnqueueJob(TryEnqueueRabbit(true,
                                                                         i));
                ASSERT(0 == sts);
            }

            do {
                bslmt::ThreadUtil::yield();
            } while (numFertileRabbits < pauseUntil);

            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                // Create a temporal gap in `shutdown` between the underlying
                // queue being disabled and the threadpool's threads being
                // joined to allow in-progress enqueues from other threadpools
                // to complete.

                threadPools[i]->enqueueJob(Delay(&barrier));
                barrier.wait();

                threadPools[i]->shutdown();
                ASSERT(0 == threadPools[i]->numPendingJobs());
            }
            for (int i = 0; i < NUM_THREADPOOLS; ++i) {
                if (0 != threadPools[i]->numPendingJobs()) {
                    delete threadPools[i];
                    threadPools[i] = new bdlmt::FixedThreadPool(
                                                        1,
                                                        THREADPOOL_QUEUE_SIZE);
                }
            }

            if (verbose && 0 == (jj + 1) % NUM_ITERATIONS_PER_DOT)
                                                          cout << "." << flush;
        }
        if (verbose) {
            cout << "\nFertile Rabbits: " << numFertileRabbits << endl;
        }

        for (int i = 0; i < NUM_THREADPOOLS; ++i) {
            delete threadPools[i];
            threadPools[i] = 0;
        }
      } break;
      case 12: {
        // --------------------------------------------------------------------
        // TESTING USAGE EXAMPLE with Functor Interface
        //   This is a duplicate of test case 11, except that we use the
        //   functor version of enqueueJob() directly.  This is discussed
        //   in the Usage documentation.
        // Plan:
        //   Call the main routine with an empty list of files to process.
        //   Assert that the call succeeds and that the resulting file list
        //   is empty.
        //
        // Testing:
        //   USAGE EXAMPLE (Functor Interface)
        // --------------------------------------------------------------------

        if (verbose) cout << "Testing: Usage Example" << endl
                          << "======================" << endl ;
        {
            bsl::vector<bsl::string> fileList;
            bsl::vector<bsl::string> outFileList;

            myFastFunctorSearch("bcep", fileList, outFileList);

            ASSERT(0 == outFileList.size());
        }
      } break;
      case 11: {
        // --------------------------------------------------------------------
        // TESTING USAGE EXAMPLE
        //   Because of the nature of the example in the header file, we cannot
        //   verify the output, so we simply very that it compiles and that the
        //   main routine can be called.
        // Plan:
        //   Call the main routine with an empty list of files to process.
        //   Assert that the call succeeds and that the resulting file list
        //   is empty.
        //
        // Testing:
        //   USAGE EXAMPLE
        // --------------------------------------------------------------------

        if (verbose) cout << "Testing: Usage Example\n"
                          << "====================================" << endl ;
        {
            bsl::vector<bsl::string> fileList;
            bsl::vector<bsl::string> outFileList;

            myFastSearch("hello", fileList, outFileList);
            ASSERT(0 == outFileList.size());
        }

      } break;
      case 10: {
        // --------------------------------------------------------------------
        // VERIFY that functors are destroyed when the thread pool is not
        // holding the lock.
        //
        // Concerns:
        //  That a functor can have bound state which might call back the
        //          the threadpool or acquire other locks.
        //
        // Plan:
        //   Create a functor which has an object bound which calls back
        //   the threadpool in its destructor.
        // --------------------------------------------------------------------

        if (verbose) cout << "Verifying that functors are destroyed.\n"
                          << "======================================" << endl ;

        enum { NTHREADS = 1,
               NQUEUE_CAPACITY = 100 };

        bslmt::ThreadAttributes attr;
        Obj mX(attr, NTHREADS, NQUEUE_CAPACITY, &testAllocator);

        STARTPOOL(mX);

        bslmt::Barrier barrier(2);
        {
            Test9Object* p = new Test9Object(&barrier, &mX);
            mX.enqueueJob(testJobFunction9, p);
        }

        barrier.wait();

      } break;
      case 9: {
        // --------------------------------------------------------------------
        // TESTING CPU time consumption of an idle pool.
        //   Verify that a threadpool consumes negligible CPU time when
        //   not being used.
        //
        // Concerns: that an idle thread pool spins the CPU.
        //
        // Plan:
        //   First measure CPU usage for 10 seconds, doing nothing.
        //   Instantiate a threadpool with a given number of threads.
        //   Capture the current cumulative CPU time consumed.
        //   Wait 10 seconds.
        //   Capture the new cumulative CPU time consumed.
        //   Require the difference between the two CPU times to be negligible.
        //
        // Testing:
        // --------------------------------------------------------------------

        if (verbose) cout << "Testing: cpu time not consumed when idle \n"
                          << "====================================" << endl ;
        {
            bslmt::ThreadAttributes attr;

            enum {
                THREADS_THREADS = 25,
                QUEUE_CAPACITY_THREADS = THREADS_THREADS,
                SLEEP_TIME  = 10            // in seconds
            };

            double startIdleCpuTime = getCurrentCpuTime();
            if (veryVerbose) {
                T_ P(startIdleCpuTime);
            }
            bslmt::ThreadUtil::microSleep(0, SLEEP_TIME);
            double consumedIdleCpuTime = getCurrentCpuTime()
                                       - startIdleCpuTime;

            startIdleCpuTime = getCurrentCpuTime();
            if (veryVerbose) {
                T_ P_(consumedIdleCpuTime);
            }
            double additiveFudge = 0.01 // to allow for imprecisions in timing
                                 + getCurrentCpuTime() - startIdleCpuTime;
                                        // to allow for I/O operations!!!
            double fudgeFactor   = 10;  // to allow for imprecisions in timing
            double maxConsumedCpuTime = fudgeFactor *
                                (additiveFudge +
                                  consumedIdleCpuTime *
                                  static_cast<double>(QUEUE_CAPACITY_THREADS));
            if (veryVerbose) {
                P(maxConsumedCpuTime);
            }

            Obj x(attr,
                  THREADS_THREADS,
                  QUEUE_CAPACITY_THREADS,
                  &testAllocator);

            STARTPOOL(x);

            if (veryVerbose) {
                T_ P_(THREADS_THREADS); P_(QUEUE_CAPACITY_THREADS);
                P(SLEEP_TIME);
            }

            double startCpuTime = getCurrentCpuTime();
            if (veryVerbose) {
                 T_ P(startCpuTime);
            }
            bslmt::ThreadUtil::microSleep(0, SLEEP_TIME);
            double consumedCpuTime = getCurrentCpuTime() - startCpuTime;

            if (veryVerbose) {
                T_ P(consumedCpuTime);
            }
            x.stop();

            // Failure if more than 10 times idle CPU time consumed per thread
            // plus 50ms (to allow for imprecisions in timing)
            if (verbose && !(consumedCpuTime < maxConsumedCpuTime)) {
                T_ P(maxConsumedCpuTime);
            }
            ASSERTV(consumedCpuTime,
                    maxConsumedCpuTime,
                    consumedCpuTime < maxConsumedCpuTime);
        }
      } break;
      case 8: {
        // --------------------------------------------------------------------
        // TESTING SYNCHRONOUS SIGNALS
        //   Verify that threads managed by the thread pool block all but the
        //   synchronous signals.
        //
        // Plan:
        //   Enqueue a function, that, when executed, verifies that all but
        //   the synchronous signals are blocked.
        //
        // Testing:
        // --------------------------------------------------------------------

#if defined(BSLS_PLATFORM_OS_UNIX)
        if (verbose) cout << "TESTING SYNCHRONOUS SIGNALS" << endl
                          << "===========================" << endl ;
        {
            bslmt::ThreadAttributes attr;
            enum {
                THREADS = 5,
                QUEUE_CAPACITY = 10
            };
            Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);
            STARTPOOL(x);
            x.enqueueJob(TestSynchronousSignals, NULL);
            x.stop();
        }
#endif
      } break;
      case 7: {
        // --------------------------------------------------------------------
        // TESTING `numActiveThreads`
        //
        // Concerns:
        //   (1) `numActiveThreads` of a stopped threadPool is 0.
        //   (2) `numActiveThreads` of a heavily loaded threadPool is
        //       numThreads.
        //   (3) `numActiveThreads` of an idle threadPool 0.
        // --------------------------------------------------------------------
          if (verbose) cout << "TESTING numActiveThreads\n"
                            << "==========================" << endl ;

          enum {
              NUM_THREADS = 5
          };

          bdlmt::FixedThreadPool tp(NUM_THREADS, NUM_THREADS);

          ASSERT(0 == tp.numActiveThreads());

          tp.start();
          bslmt::Barrier barrier(NUM_THREADS+1);
          for (int i = 0; i < NUM_THREADS; ++i) {
              tp.enqueueJob(bdlf::BindUtil::bind(&bslmt::Barrier::wait,
                                                 &barrier));
          }

          for (int i = 0; i < 100; ++i) {
            if (NUM_THREADS == tp.numActiveThreads()) {
                break;
            }
              bslmt::ThreadUtil::microSleep(10000); // 10 ms
          }
          ASSERT(NUM_THREADS == tp.numActiveThreads());

          barrier.wait();

          for (int i = 0; i < 100; ++i) {
            if (0 == tp.numActiveThreads()) {
                break;
            }
              bslmt::ThreadUtil::microSleep(10000); // 10 ms
          }
          ASSERT(0 == tp.numActiveThreads());

          tp.shutdown();

          ASSERT(0 == tp.numActiveThreads());

      } break;
      case 6: {
        // --------------------------------------------------------------------
        // TESTING a job enqueuing other jobs
        //   Verify that an enqueued job, when executed, can enqueue jobs.
        //
        // Plan:
        //   Enqueue a function, that, when executed, increments a global
        //   counter (initialized to zero) and enqueues itself if the
        //   counter has reached a limit.
        //
        // Testing:
        //   int enqueueJob(FixedThreadPoolJobFunc , void *);
        // --------------------------------------------------------------------

        if (verbose) cout << "TESTING a job enqueuing other jobs\n"
                          << "====================================" << endl ;
        {
            bslmt::ThreadAttributes attr;
            Obj localX(attr, THREADS, QUEUE_CAPACITY, &testAllocator);
            xP = &localX;
            STARTPOOL(localX);
            localX.enqueueJob(&testJobFunction5, NULL);
            barrier.wait();
            ASSERT(DEPTH_LIMIT == depthCounter);
            if (veryVerbose) { T_ P(depthCounter); }
        }

      } break;
      case 5: {
        // --------------------------------------------------------------------
        // TESTING `tryEnqueueJob`
        //   Verify that tryEnqueueJob does not block,
        //
        // Plan:
        //   First, for a sequence of independent numbers N of threads and
        //   queue capacities, create a thread pool with N threads and capacity
        //   M, but before starting it try to enqueue a job and verify that it
        //   returns a negative value.  Then start the pool, and try enqueuing
        //   N jobs that block on a barrier.  Verify that the next M jobs are
        //   enqueued successfully, but that the next job fails to enqueue,
        //   returning a positive value.  Then free all the jobs to avoid a
        //   timeout.  Finally, verify asserted precondition violations are
        //   detected when enabled.
        //
        // Testing:
        //   int tryEnqueueJob(FixedThreadPoolJobFunc , void *);
        // --------------------------------------------------------------------

        static const struct {
            int d_lineNum;
            int d_numThreads;
            int d_maxNumJobs;
        } VALUES[] = {
            //line min threads max threads
            //---- ----------- -----------
            { L_ ,         2 ,        2 },
            { L_ ,         10,        10 },
            { L_ ,         10,        50 },
            { L_ ,         50,        75},
            { L_ ,         25,        80}
        };
        const int NUM_VALUES = sizeof VALUES / sizeof *VALUES;

        if (verbose) cout << "TESTING `tryEnqueueJob`\n"
                          << "=======================" << endl ;

        for (int i = 0; i < NUM_VALUES; ++i) {
            const int THREADS  = VALUES[i].d_numThreads;
            const int QUEUE_CAPACITY  = VALUES[i].d_maxNumJobs;

            TestJobFunctionArgs1 emptyArgs;  // lifetime must exceed pool's
            emptyArgs.d_startBarrier_p = 0;
            emptyArgs.d_stopBarrier_p  = 0;

            bslmt::ThreadAttributes attr;
            Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);
            const Obj& X = x;

            bslmt::Barrier startBarrier(THREADS + 1);
            bslmt::Barrier stopBarrier(THREADS + 1);

            TestJobFunctionArgs1 args;
            args.d_startBarrier_p = &startBarrier;
            args.d_stopBarrier_p  = &stopBarrier;

            ASSERT(0 != x.tryEnqueueJob(testJobFunction3, &args));

            STARTPOOL(x);

            for (int j = 0; j < THREADS; ++j) {
                ASSERTV(i, 0 == x.tryEnqueueJob(testJobFunction3, &args));
            }
            startBarrier.wait(); // make sure that threads have indeed started
            ASSERTV(i, 0 == X.numPendingJobs()); // and that queue is empty

            for (int j = 0; j < QUEUE_CAPACITY; ++j) {
                ASSERTV(i, 0 == x.tryEnqueueJob(testJobFunction3,
                                                &emptyArgs));
            }
            // queue must now be full
            ASSERTV(i, Obj::e_FULL == x.tryEnqueueJob(testJobFunction3,
                                                      &emptyArgs));

            stopBarrier.wait(); // unblock threads
        }

        if (verbose) cout << "\nNegative Testing." << endl;
        {
            bsls::AssertTestHandlerGuard hG;

            Obj mX(1, 1);

            {
                bdlmt::FixedThreadPool::Job job(bdlf::BindUtil::bindR<void>(
                                                 testJobFunction1, (void *)0));

                ASSERT_PASS(mX.tryEnqueueJob(job));
                ASSERT_PASS(mX.tryEnqueueJob(
                                            bslmf::MovableRefUtil::move(job)));
                ASSERT_PASS(mX.tryEnqueueJob(testJobFunction1, 0));
            }
            {
                bdlmt::FixedThreadPool::Job job;

                ASSERT_FAIL(mX.tryEnqueueJob(job));
                ASSERT_FAIL(mX.tryEnqueueJob(
                                            bslmf::MovableRefUtil::move(job)));
                ASSERT_FAIL(mX.tryEnqueueJob(0, 0));
            }
        }

      } break;
      case 4: {
        // --------------------------------------------------------------------
        // TESTING `drain` and `stop` and `shutdown`
        //   Verify that the `drain`, `stop` and `shutdown` behave as expected.
        //
        // Plan:
        //   First, for a sequence of independent number of threads, create a
        //   thread pool and verify that those threads are started.  Then spool
        //   the same number of jobs and assert they all the jobs are actively
        //   being processed without any of them blocking the others.  Finally
        //   let them complete and verify that after all the jobs have
        //   completed, those threads are again waiting.
        //
        //   Next, for a sequence of independent number N of threads and queue
        //   capacity, create a thread pool and verify that N threads are
        //   started.  Then spool more jobs to fill the queue to capacity and
        //   assert that N of them are being processed while the others are
        //   enqueued.  Next let the jobs complete and assert that after
        //   shutting down the pool, all the threads are stopped.
        //
        //   Then, verify asserted precondition violations are detected when
        //   enabled.
        //
        //   Finally, verify that the global allocator was unused, verifying
        //   that the test allocator was used for thread creation.
        //
        // Testing:
        //   int enqueueJob(FixedThreadPoolJobFunc , void *);
        //   void stop();
        //   void drain();
        //   void shutdown();
        // --------------------------------------------------------------------

        ASSERT(0 == completionGuard.guard(bsls::TimeInterval(270, 0),
                                          bsl::format("case {}", test)));

        static const struct {
            int d_lineNum;
            int d_numThreads;
            int d_maxNumJobs;
        } VALUES[] = {
            //line num threads max num jobs
            //---- ----------- ------------
            { L_ ,         2 ,        2 },
            { L_ ,         10,        10 },
            { L_ ,         10,        50 },
            { L_ ,         50,        75},
            { L_ ,         25,        80}
        };
        const int NUM_VALUES = sizeof VALUES / sizeof *VALUES;

        ASSERT(0 == Obj::e_SUCCESS);

        if (verbose) cout << "Testing: `drain`, `stop`, and `shutdown`\n"
                          << "=======================================" << endl;

        bslma::TestAllocator ga(veryVeryVerbose);
        bslma::Default::setGlobalAllocator(&ga);

        if (veryVerbose) cout << "\tTesting: `drain`\n"
                              << "\t----------------" << endl;

        for (int i = 0; i < NUM_VALUES; ++i) {
            const int THREADS  = VALUES[i].d_numThreads;
            const int QUEUE_CAPACITY  = VALUES[i].d_maxNumJobs;

            bslmt::Mutex mutex;
            bslmt::Condition startCond;
            bslmt::Condition stopCond;
            TestJobFunctionArgs args;

            args.d_mutex_p = &mutex;
            args.d_startCond = &startCond;
            args.d_stopCond = &stopCond;
            args.d_count = 0;

            bslmt::ThreadAttributes attr;
            Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);
            const Obj& X = x;

            ASSERTV(i, THREADS        == X.numThreads());
            ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
            ASSERTV(i, 0              == X.numThreadsStarted());
            if (veryVerbose) {
                T_ P_(i); T_ P_(THREADS); P(QUEUE_CAPACITY);
            }

            ASSERT(Obj::e_DISABLED == x.enqueueJob(testJobFunction1, &args));

            STARTPOOL(x);
            ASSERTV(i, 0 == x.numPendingJobs());

            mutex.lock();
            for (int j = 0; j < THREADS; j++) {
                args.d_startSig = 0;
                args.d_stopSig = 0;
                x.enqueueJob(testJobFunction1, &args);
                while ( !args.d_startSig ) {
                    startCond.wait(&mutex);
                }
            }
            if (veryVeryVerbose) {
                T_ P_(X.numActiveThreads()); P(X.numPendingJobs());
            }
            args.d_stopSig++;
            mutex.unlock();
            stopCond.broadcast();
            x.drain();
            if (veryVeryVerbose) {
                T_ P_(X.numThreadsStarted()); P(X.queueCapacity());
            }
            ASSERTV(i, THREADS == X.numThreadsStarted());
            ASSERTV(i, 0       == X.numPendingJobs());

            // We can't assert necessarily that the number of active threads is
            // 0, since the threads that are running the barrier in drain() may
            // still be running, although none of our functors should be
            // running.
        }

        if (veryVerbose) cout << "\n\tTesting: `stop`"
                              << "\n\t--------------" << endl;

        for (int i = 0; i < NUM_VALUES; ++i) {
            const int THREADS  = VALUES[i].d_numThreads;
            const int QUEUE_CAPACITY  = VALUES[i].d_maxNumJobs;

            bslmt::Mutex mutex;
            bslmt::Condition startCond;
            bslmt::Condition stopCond;
            TestJobFunctionArgs args;

            args.d_mutex_p = &mutex;
            args.d_startCond = &startCond;
            args.d_stopCond = &stopCond;
            args.d_count = 0;

            bslmt::ThreadAttributes attr;
            Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);

            const Obj& X = x;

            if (veryVerbose) {
                T_ P_(i); T_ P_(THREADS); P(QUEUE_CAPACITY);
            }

            ASSERTV(i, 0              == X.numThreadsStarted());
            ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());

            STARTPOOL(x);
            ASSERTV(i, THREADS        == X.numThreadsStarted());

            mutex.lock();
            for (int j = 0; j < QUEUE_CAPACITY; j++) {
                args.d_startSig = 0;
                args.d_stopSig = 0;
                x.enqueueJob(testJobFunction1, &args);
                while (j < THREADS && !args.d_startSig ) {
                    startCond.wait(&mutex);
                }
            }
            args.d_stopSig++;
            mutex.unlock();
            stopCond.broadcast();
            x.stop();
            ASSERT(QUEUE_CAPACITY == args.d_count);
            ASSERT(0 == X.numThreadsStarted());
            ASSERT(0 == X.numActiveThreads());
            ASSERT(0 == X.numPendingJobs());
            if (veryVeryVerbose) {
                T_ P_(X.numActiveThreads()); P(X.numPendingJobs());
            }
        }

        if (veryVerbose) cout << "\n\tTesting: `shutdown`"
                              << "\n\t------------------"
                              << endl;

        for (int i = 0; i < NUM_VALUES; ++i) {
            const int THREADS  = VALUES[i].d_numThreads;
            const int QUEUE_CAPACITY  = VALUES[i].d_maxNumJobs;

            if (veryVerbose) {
                T_ P_(i); T_ P_(THREADS); P(QUEUE_CAPACITY);
            }

            bslmt::Mutex mutex;
            bslmt::Condition startCond;
            bslmt::Condition stopCond;
            TestJobFunctionArgs args;

            args.d_mutex_p = &mutex;
            args.d_startCond = &startCond;
            args.d_stopCond = &stopCond;
            args.d_count = 0;

            bslmt::ThreadAttributes attr;
            attr.setThreadName("OtherName");
            Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);

            const Obj& X = x;

            ASSERTV(i, THREADS        == X.numThreads());
            ASSERTV(i, 0              == X.numThreadsStarted());
            ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());

            if (veryVerbose) cout << "\tStarting pool.\n";
            STARTPOOL(x);
            mutex.lock();
            for (int j=0; j < QUEUE_CAPACITY; ++j) {
                args.d_startSig = 0;
                args.d_stopSig = 0;
                x.enqueueJob(testJobFunction1,&args);
                while (j < THREADS && !args.d_startSig ) {
                    startCond.wait(&mutex);
                }
            }
            ASSERT(THREADS                  == X.numThreadsStarted());
            ASSERT(QUEUE_CAPACITY - THREADS == X.numPendingJobs());
            if (veryVeryVerbose) {
                T_ P(X.queueCapacity());
                T_ P_(X.numActiveThreads()); P(x.numPendingJobs());
            }
            for (int j = 0; j < THREADS; ++j ) {
                x.enqueueJob(&testJobFunction2, &args);
                if (veryVerbose) cout << "\tEnqueuing job2.\n";
            }
            ASSERT(THREADS        == X.numThreadsStarted());
            ASSERT(QUEUE_CAPACITY == X.numPendingJobs());
            if (veryVeryVerbose) {
                T_ P(X.queueCapacity());
                T_ P_(X.numActiveThreads()); P(X.numPendingJobs());
            }
            args.d_stopSig++;
            stopCond.broadcast();
            mutex.unlock();
            x.shutdown();

            ASSERT(0 == X.numThreadsStarted());
            ASSERT(0 == X.numActiveThreads());
            ASSERT(0 == X.numPendingJobs());
            if (veryVeryVerbose) {
                T_ P_(X.numThreadsStarted()); P(X.queueCapacity());
                T_ P_(X.numActiveThreads()); P(X.numPendingJobs());
            }
        }

        if (verbose) cout << "\nNegative Testing." << endl;
        {
            bsls::AssertTestHandlerGuard hG;

            Obj mX(1, 1);

            {
                bdlmt::FixedThreadPool::Job job(bdlf::BindUtil::bindR<void>(
                                                 testJobFunction1, (void *)0));

                ASSERT_PASS(mX.enqueueJob(job));
                ASSERT_PASS(mX.enqueueJob(bslmf::MovableRefUtil::move(job)));
                ASSERT_PASS(mX.enqueueJob(testJobFunction1, 0));
            }
            {
                bdlmt::FixedThreadPool::Job job;

                ASSERT_FAIL(mX.enqueueJob(job));
                ASSERT_FAIL(mX.enqueueJob(bslmf::MovableRefUtil::move(job)));
                ASSERT_FAIL(mX.enqueueJob(0, 0));
            }
        }

        ASSERT(0 == ga.numAllocations());
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // TESTING DIRECT ACCESSORS:
        //   Verify that the threadpool correctly initializes with the
        //   specified max/min threads and idle time values.
        //
        // Plan:
        //   For each of a sequence of independent number of threads and queue
        //   capacities, construct a threadpool object and verify that the
        //   values are as expected.  Verify the threadpool correctly registers
        //   metrics.
        //
        // Testing:
        //   int numThreads() const;
        //   int queueCapacity() const;
        //   bdlmt::FixedThreadPool(numThreads, maxNumPendingJobs, *bA);
        //   bdlmt::FixedThreadPool(nT, maxNPJ, mI, *mR, *bA);
        //   bdlmt::FixedThreadPool(attributes, nT, maxNPJ, *bA);
        //   bdlmt::FixedThreadPool(attributes, nT, maxNPJ, mI, *mR, *bA);
        //   ~bdlmt::FixedThreadPool();
        // --------------------------------------------------------------------

        if (verbose) cout << "Testing: direct accessors\n"
                          << "=========================" << endl;
        {
            static const struct {
                int d_lineNum;
                int d_numThreads;
                int d_maxNumJobs;
            } VALUES[] = {
                //line num threads queue capacity
                //---- ----------- --------------
                { L_ ,         10,        50 },
                { L_ ,         50,        100},
                { L_ ,         2 ,        22 },
                { L_ ,        100,        200}
            };

            const int NUM_VALUES = sizeof VALUES / sizeof *VALUES;

            TestMetricsAdapter defaultAdapter;
            TestMetricsAdapter otherAdapter;

            bdlm::MetricsRegistry& defaultRegistry =
                                      bdlm::MetricsRegistry::defaultInstance();
            bdlm::MetricsRegistry  otherRegistry;

            defaultRegistry.setMetricsAdapter(&defaultAdapter);
            otherRegistry.setMetricsAdapter(&otherAdapter);

            for (int i = 0; i < NUM_VALUES; ++i) {
                const int THREADS  = VALUES[i].d_numThreads;
                const int QUEUE_CAPACITY  = VALUES[i].d_maxNumJobs;

                if (veryVerbose) {
                    T_ P_(i); T_ P_(THREADS); P(QUEUE_CAPACITY);
                }

                {
                    Obj x(THREADS, QUEUE_CAPACITY, &testAllocator);

                    const Obj& X = x;

                    ASSERTV(i, THREADS        == X.numThreads());
                    ASSERTV(i, 0              == X.numThreadsStarted());
                    ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                }
                ASSERT(defaultAdapter.verify(""));
                defaultAdapter.reset();

                {
                    Obj x(THREADS, QUEUE_CAPACITY, "", 0, &testAllocator);

                    const Obj& X = x;

                    ASSERTV(i, THREADS        == X.numThreads());
                    ASSERTV(i, 0              == X.numThreadsStarted());
                    ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                }
                ASSERT(defaultAdapter.verify(""));
                defaultAdapter.reset();

                {
                    Obj x(THREADS, QUEUE_CAPACITY, "a", 0, &testAllocator);

                    const Obj& X = x;

                    ASSERTV(i, THREADS        == X.numThreads());
                    ASSERTV(i, 0              == X.numThreadsStarted());
                    ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                }
                ASSERT(defaultAdapter.verify("a"));
                defaultAdapter.reset();

                {
                    Obj x(THREADS,
                          QUEUE_CAPACITY,
                          "b",
                          &otherRegistry,
                          &testAllocator);

                    const Obj& X = x;

                    ASSERTV(i, THREADS        == X.numThreads());
                    ASSERTV(i, 0              == X.numThreadsStarted());
                    ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                }
                ASSERT(otherAdapter.verify("b"));
                otherAdapter.reset();

                bslmt::ThreadAttributes  attrNoName;
                bslmt::ThreadAttributes  attrName1;
                bslmt::ThreadAttributes  attrName2;

                const char *ATTR_NAME[] = { "", "name1", "name2" };

                attrName1.setThreadName(ATTR_NAME[1]);
                attrName2.setThreadName(ATTR_NAME[2]);

                bslmt::ThreadAttributes *ATTRS[] = { &attrNoName,
                                                     &attrName1,
                                                     &attrName2 };

                const int NUM_ATTRS = sizeof ATTRS / sizeof *ATTRS;

                for (int j = 0; j < NUM_ATTRS; ++j) {
                    bslmt::ThreadAttributes attr(*ATTRS[j]);

                    {
                        Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);

                        const Obj& X = x;

                        ASSERTV(i, THREADS        == X.numThreads());
                        ASSERTV(i, 0              == X.numThreadsStarted());
                        ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                    }
                    ASSERT(defaultAdapter.verify(ATTR_NAME[j]));
                    defaultAdapter.reset();

                    {
                        Obj x(attr,
                              THREADS,
                              QUEUE_CAPACITY,
                              "",
                              0,
                              &testAllocator);

                        const Obj& X = x;

                        ASSERTV(i, THREADS        == X.numThreads());
                        ASSERTV(i, 0              == X.numThreadsStarted());
                        ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                    }
                    ASSERT(defaultAdapter.verify(""));
                    defaultAdapter.reset();

                    {
                        Obj x(attr,
                              THREADS,
                              QUEUE_CAPACITY,
                              "a",
                              0,
                              &testAllocator);

                        const Obj& X = x;

                        ASSERTV(i, THREADS        == X.numThreads());
                        ASSERTV(i, 0              == X.numThreadsStarted());
                        ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                    }
                    ASSERT(defaultAdapter.verify("a"));
                    defaultAdapter.reset();

                    {
                        Obj x(attr,
                              THREADS,
                              QUEUE_CAPACITY,
                              "b",
                              &otherRegistry,
                              &testAllocator);

                        const Obj& X = x;

                        ASSERTV(i, THREADS        == X.numThreads());
                        ASSERTV(i, 0              == X.numThreadsStarted());
                        ASSERTV(i, QUEUE_CAPACITY == X.queueCapacity());
                    }
                    ASSERT(otherAdapter.verify("b"));
                    otherAdapter.reset();
                }
            }
        }
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // BREATHING TEST:
        //   Make sure standard usage works as expected.
        //
        // Plan:
        //   Create a thread pool, assert that the accessors have the expected
        //   value, start the pool, enqueue an empty job, drain the pool, and
        //   declare victory.
        //
        // TESTING:
        //   This test case exercises basic functionality but tests *nothing*.
        // --------------------------------------------------------------------

        bslmt::ThreadAttributes attr;
        const int THREADS  = 10;
        const int QUEUE_CAPACITY  = 50;
        Obj x(attr, THREADS, QUEUE_CAPACITY, &testAllocator);

        ASSERT(0              == x.numThreadsStarted());
        ASSERT(QUEUE_CAPACITY == x.queueCapacity());
        ASSERT(0              == x.numPendingJobs());

        STARTPOOL(x);
        ASSERT(THREADS        == x.numThreadsStarted());
        ASSERT(QUEUE_CAPACITY == x.queueCapacity());
        ASSERT(0              == x.numPendingJobs());

        x.drain();

      } break;
      case 1: {
        // --------------------------------------------------------------------
        // TESTING HELPER FUNCTIONS
        //   Verify that the support functions used to test
        //   `bdlmt::FixedThreadPool` behave as expected.  The
        //   `testJobFunction1` function is expected to increment the supplied
        //   counter, signal a condition variable indicating that it has
        //   started, and wait for a stop condition to be signaled before
        //   exiting.  `testJobFunction2` is expected to simply increment the
        //   supplied counter, signal a condition variable, indicating that it
        //   has started, and exit.
        //
        // Plan:
        //   First create NITERATIONS threads that call `testJobFunction1`.
        //   After each thread is started, verify that it increments the
        //   counter properly and that it waits for the stop condition before
        //   returning.  Then signal the stop the and verify that all the
        //   threads exit.
        //
        //   Next create NITERATIONS threads that call `testJobFunction2`.
        //   After each thread is started, verify that it increments the
        //   counter properly.  Finally verify that each thread exits properly.
        //
        // Testing:
        //   testJobFunction1(TestJobFunctionArgs *d_args);
        //   testJobFunction2(TestJobFunctionArgs *d_args);
        //   testJobFunction3(TestJobFunctionArgs1 *d_args);
        // --------------------------------------------------------------------

        if (verbose) cout << "HELPER FUNCTION TEST" << endl
                          << "====================" << endl;

        {
            const int NITERATIONS=50;

            if (veryVerbose) cout << "\tTesting: `testJobFunction1`" << endl
                                  << "\t===========================" << endl;

            bslmt::Mutex mutex;
            bslmt::Condition startCond;
            bslmt::Condition stopCond;
            TestJobFunctionArgs args;

            args.d_mutex_p = &mutex;
            args.d_startCond = &startCond;
            args.d_stopCond = &stopCond;
            args.d_count = 0;

            bslmt::ThreadUtil::Handle threadHandles[NITERATIONS];
            bslmt::ThreadAttributes attributes;
            attributes.setThreadName("bdl.FixPool:0");

            mutex.lock();
            for (int i=0; i<NITERATIONS; ++i) {
                args.d_startSig = 0;
                args.d_stopSig = 0;
                bslmt::ThreadUtil::createWithAllocator(
                          &threadHandles[i],
                          attributes,
                          &testThreadJobFunction1,
                          &args,
                          &testAllocator);
                while ( !args.d_startSig ) {
                    startCond.wait(&mutex);
                }
                ASSERTV(i, (i+1) == args.d_count);
            }
            args.d_stopSig++;
            stopCond.broadcast();
            mutex.unlock();
            ASSERT(NITERATIONS == args.d_count);

            for (int i=0; i<NITERATIONS; ++i) {
                bslmt::ThreadUtil::join(threadHandles[i]);
            }
        }

        if (veryVerbose) cout << "\tTesting: `testJobFunction2`\n"
                              << "\t===========================" << endl;
        {
            const int NITERATIONS=50;

            bslmt::Mutex mutex;
            bslmt::Condition startCond;
            bslmt::Condition stopCond;
            TestJobFunctionArgs args;

            args.d_mutex_p = &mutex;
            args.d_startCond = &startCond;
            args.d_stopCond = &stopCond;
            args.d_count = 0;

            bslmt::ThreadUtil::Handle threadHandles[NITERATIONS];
            bslmt::ThreadAttributes attributes;

            for (int i=0; i<NITERATIONS; ++i) {
                mutex.lock();
                args.d_startSig=0;
                args.d_stopSig=0;
                bslmt::ThreadUtil::createWithAllocator(
                          &threadHandles[i],
                          attributes,
                          &testThreadJobFunction2,
                          &args,
                          &testAllocator);
                while (!args.d_startSig) {
                    startCond.wait(&mutex);
                }
                ASSERTV(i, (i+1) == args.d_count);
                mutex.unlock();
            }
            ASSERT(NITERATIONS == args.d_count);

            for (int i=0; i<NITERATIONS; ++i) {
                bslmt::ThreadUtil::join(threadHandles[i]);
            }
        }

        if (veryVerbose) cout << "\tTesting: `testJobFunction3`\n"
                              << "\t===========================" << endl;
        {
            const int NITERATIONS=50;

            bslmt::Barrier startBarrier(NITERATIONS + 1);
            bslmt::Barrier stopBarrier(NITERATIONS + 1);
            TestJobFunctionArgs1 args;

            args.d_startBarrier_p = &startBarrier;
            args.d_stopBarrier_p  = &stopBarrier;
            args.d_count = 0;

            bslmt::ThreadUtil::Handle threadHandles[NITERATIONS];
            bslmt::ThreadAttributes attributes;

            for (int i=0; i<NITERATIONS; ++i) {
                bslmt::ThreadUtil::createWithAllocator(
                          &threadHandles[i],
                          attributes,
                          &testThreadJobFunction3,
                          &args,
                          &testAllocator);
            }
            ASSERT(0 == args.d_count);
            startBarrier.wait();
            // All threads increment args.d_count
            stopBarrier.wait();
            ASSERT(NITERATIONS == args.d_count);

            for (int i=0; i<NITERATIONS; ++i) {
                bslmt::ThreadUtil::join(threadHandles[i]);
            }
        }

      } break;
      case -1: {
        // --------------------------------------------------------------------
        // TESTING PERFORMANCE SCALABILITY
        //   Verify that enqueuing on multiple threads scales linearly with the
        //   number of threads.
        //
        // Plan:
        //   Enqueue a large number of jobs that perform an loop long enough to
        //   ensure that the jobs don't get dequeued faster than they are
        //   enqueued.  This is necessary because as we add more threads, with
        //   only one thread enqueuing the jobs, the queue is going to get
        //   depleted at a faster rate, but we want to measure the effect of
        //   contention on the job queue and not the contention on the jobs
        //   (which would happen if the jobs were accessing some common
        //   resource).  We also want to see the plateau which is the number of
        //   threads needed to keep the queue small (i.e., to deplete as fast
        //   as it is enqueued), and that number will depend on how long the
        //   jobs take.  However, for that number to be meaningful, the jobs
        //   must all take the same amount of time, regardless of how many
        //   threads.  Display the elapsed time as a function of the number of
        //   threads.
        //
        // Testing:
        //   TESTING PERFORMANCE SCALABILITY
        // --------------------------------------------------------------------

        if (verbose)
            cout << "TESTING Scalability with several threads\n"
                 << "========================================" << endl ;

        if (verbose)
            cout << "\tUse the verbose parameter to control how long\n"
               << "\t  the jobs should take (10=fast, 100=medium, 500=slow)\n"
               << "\tUsing value " << verbose << "\n";

        const int MAX_NTHREADS = 10;
        for (int i = 1; i < MAX_NTHREADS; ++i)
        {
            cout << "\tUsing " << i << " threads.\n";
            bslmt::ThreadAttributes attr;
            const int NTHREADS = i;
            const int NQUEUE_CAPACITY = 10000;

            Obj localX(attr, NTHREADS, NQUEUE_CAPACITY, &testAllocator);
            const int ITERATIONS = 1000 * 1000;
            double queueSize(0); // to avoid overflows and casts

            bsls::Stopwatch timer;  timer.start();
            xP = &localX;
            STARTPOOL(localX);
            const Obj::Job job(bdlf::BindUtil::bind(&testJobFunction4,
                                                    verbose ? verbose : 100));
            for (int i = 0; i < ITERATIONS; ++i) {
                localX.enqueueJob(job);
                queueSize += localX.numPendingJobs();
            }
            localX.drain();
            double averageQueueSize = queueSize / ITERATIONS;
            P(averageQueueSize);
            P(timer.elapsedTime());
            localX.shutdown();
        }
      } break;
      case -2: {
          if (4 != argc) {
              cout << "USAGE: " << argv[0] << " <filename> <name>" << endl;
              return 0;
          }
          bsl::string filename = argv[2];
          bsl::string name     = argv[3];

          bsl::set<bsl::string> have;
          bool                  needHeader = false;
          {
              FILE *f = fopen(filename.c_str(), "r");
              if (f) {
                  char s[1024];
                  fgets(s, sizeof s, f);  // skip header
                  while (fgets(s, sizeof s, f)) {
                      char *ss = s;
                      for (int i = 0; i < 5; ++i) {
                          while (*ss != ',') ++ss;
                          ++ss;
                      }
                      --ss;
                      *ss = '\0';
                      cout << "have: " << s << endl;
                      have.insert(s);
                  }
                  fclose(f);
              }
              else {
                  needHeader = true;
              }
          }

          FILE *f = fopen(filename.c_str(), "a");
          if (!f) {
              cout << "ERROR:  could not open " << filename << endl;
              return 0;                                               // RETURN
          }

          if (needHeader) {
              fprintf(f,
                      "ALG,#PUSH,#POOL,PUSH BUSY,POOL BUSY,0%%,"
                       "10%%,20%%,30%%,40%%,50%%,60%%,70%%,80%%,90%%,100%%\n");
          }

          int threadCount[]  = { 1, 2, 4, 8, 16 };
          int numThreadCount = static_cast<int>(sizeof threadCount
                                                        / sizeof *threadCount);

          int busyWork[]  = { 20, 100, 500, 1000, 5000 };
          int numBusyWork = static_cast<int>(sizeof busyWork
                                                           / sizeof *busyWork);

          for (int nPush = 0; nPush < numThreadCount; ++nPush) {
              for (int nPool = 0; nPool < numThreadCount; ++nPool) {
                  for (int bwPush = 0; bwPush < numBusyWork; ++bwPush) {
                      for (int bwPool = 0; bwPool < numBusyWork; ++bwPool) {
                          const int numPush  = threadCount[nPush];
                          const int numPool  = threadCount[nPool];
                          const int busyPush = busyWork[bwPush];
                          const int busyPool = busyWork[bwPool];
                          if (4 <= numPool) {
                              char s[1024];
                              snprintf(s,
                                       sizeof s,
                                       "%s,%i,%i,%i,%i",
                                       name.c_str(),
                                       numPush,
                                       numPool,
                                       busyPush,
                                       busyPool);

                              if (have.end() == have.find(s)) {
                                  have.insert(s);
                                  bsl::cout << s << bsl::endl;
                                  performanceTest(f,
                                                  s,
                                                  numPush,
                                                  numPool,
                                                  busyPush,
                                                  busyPool);
                              }
                          }
                      }
                  }
              }
          }

          fclose(f);
      } break;
      case -3: {
        // --------------------------------------------------------------------
        // LOST CONDITION SIGNAL REPRODUCTION
        //
        // Concerns:
        // 1. The underlying implementation has a lost signal bug in condition
        //    variable (e.g.,
        //    https://sourceware.org/bugzilla/show_bug.cgi?id=25847).
        //
        // Plan:
        // 1. Create a `bdlmt::FixedThreadPool`.  Repeatedly enqueue a job and
        //    wait for the pool to empty.  If the output stops having the text
        //    from the pool threads (that should occur every minute), the issue
        //    has been reproduced.  An additional thread outputs text every
        //    five minutes to aid in detection.  Note that this test typically
        //    requires *days* to reproduce the issue.
        // --------------------------------------------------------------------

        if (verbose) {
            cout << "LOST CONDITION SIGNAL REPRODUCTION" << endl
                 << "==================================" << endl;
        }

        bslmt::FastPostSemaphoreImplWorkaroundUtil::
                                           removePostAlwaysSignalsMitigation();

        bdlmt::FixedThreadPool pool(4, 32);
        pool.start();
        while (!pool.isStarted()) {
            bslmt::ThreadUtil::yield();
        }

        bslmt::ThreadUtil::Handle logActivityHandle;

        bslmt::ThreadUtil::create(&logActivityHandle,
                                  logActivity,
                                  0);

        bdlt::Datetime lastLog = bdlt::CurrentTime::local();
        bsl::cout << lastLog << bsl::endl;

        bsls::AtomicInt64 stop;
        stop = 0;

        const Obj::Job job(bdlf::BindUtil::bind(&testJobRecordNowMicroseconds,
                                                &stop));

        while (1) {
            bslmt::ThreadUtil::yield();
            bslmt::ThreadUtil::yield();
            bslmt::ThreadUtil::yield();

            stop = 0;
            bdlt::Datetime start = bdlt::CurrentTime::local();
            pool.enqueueJob(job);
            while (0 == stop) {
                bslmt::ThreadUtil::yield();
            }
            while (0 != pool.numActiveThreads()) {
                bslmt::ThreadUtil::yield();
            }

            if (1 <= (start - lastLog).totalMinutes()) {
                bsl::cout << start << bsl::endl;
                lastLog = start;
            }
        }
      } break;
      default: {
        cerr << "WARNING: CASE `" << test << "' NOT FOUND." << endl;
        testStatus = -1;
      }
    }

    ASSERT(0 == globalAllocator.numAllocations());

    if (testStatus > 0) {
        cerr << "Error, non-zero test status = " << testStatus << "." << endl;
    }

    return testStatus;
}

// ----------------------------------------------------------------------------
// Copyright 2024 Bloomberg Finance L.P.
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
