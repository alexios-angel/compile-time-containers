// Other headers define macros with short names. ctc may use none of them.
#ifdef _WIN32
#include <windows.h> // with min and max
#endif

// All that ctc includes comes first, for that isn't its own.
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <new>
#include <numeric>

// windows.h
#undef min
#undef max
#undef small
#undef interface
#undef near
#undef far
#undef hyper
#undef pascal
#undef cdecl
#define min(a, b) a macro
#define max(a, b) a macro
#define small a macro
#define interface a macro
#define near a macro
#define far a macro
#define hyper a macro
#define pascal a macro
#define cdecl a macro

// Qt
#define emit a macro
#define signals a macro
#define slots a macro
#define foreach a macro
#define forever a macro

// AssertMacros.h of macOS
#define check(x) a macro
#define verify(x) a macro
#define require(x, y) a macro

// X.h, and what GCC defines by itself with GNU extensions
#define None a macro
#define Bool a macro
#define Status a macro
#define Success a macro
#define Always a macro
#undef unix
#undef linux
#define unix a macro
#define linux a macro
#define major(x) a macro
#define minor(x) a macro

// complex.h, and Arduino.h
#undef I
#define I a macro
#define F(x) a macro
#define bit(x) a macro
#define round(x) a macro

#include <ctc.hpp>

#include "check.hpp"

CHECK(ctc::vector<int, 3>{1, 2, 3}.back() == 3);
CHECK(ctc::map<ctc::string<4>, int, 3>{{"one", 1}, {"two", 2}}.at("two") == 2);
CHECK(ctc::unordered_set<int, 9>{1, 2, 3, 2}.size() == 3);
CHECK(ctc::list<int, 3>{1, 2, 3} == ctc::list<int, 4>{1, 2, 3});
CHECK_RUNNING(ctc::cfunction<int(int)>([](int x) { return x + 1; })(1) == 2);

int main() { return check::all(); }
