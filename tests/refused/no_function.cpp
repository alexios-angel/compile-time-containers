// ctc: there is no function to call
#include <ctc/cfunction.hpp>

#if CTC_STANDARD > 201703L
constexpr int result = ctc::cfunction<int(int)>()(1);
#else
#error ctc: there is no function to call while compiling C++17
#endif
