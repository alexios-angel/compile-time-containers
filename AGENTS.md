# Instructions for AI assistants

- Run `./check` before you say that something works. CI runs the same script.
- Break new code on purpose, and see that a test notices.
- Change the README when what a user sees changes.
- Never change what is in `tests/cxx20/`. It shows that programs written for the first version
  still compile.

## What has to stay true

- Everything works in C++17, for GCC 9, clang 14 and MSVC 14.29 and everything newer. Ask for C++20
  with `CTC_STANDARD > 201703L`, in a test, too: `__cplusplus` is only 201709L with GCC 10, and always
  199711L with MSVC. GCC 9 has too little of C++20, and gets C++17.
- `include/ctc/base.hpp` is the only header that includes something from outside. Another header there
  costs every user more than most containers do, so measure it first.
- What `std` has under a name works here as it does there. What differs is in the README, with the
  reason.
- A container is a template argument as long as its elements are one: no private data, no pointers
  into itself. While compiling, a place that isn't used holds `T{}`.
- A broken promise of the caller ends in `CTC_REQUIRE`, never in undefined behavior.
- Functions in `storage.hpp` take an array and numbers of places, not pointers: GCC keeps something in
  memory for each pointer that it works out while compiling.
- Don't call `__builtin_memchr` or `__builtin_strchr` in a constexpr function. GCC works them out
  wrongly there if the text has an offset.
- A new container is one header and one line in `ctc.hpp`. If it needs more, a layer is missing.

## Commits

- Hooks check each commit. When one is refused, read every line of the list, mend the message or
  the code, and commit again. Never use `--no-verify`.
- Write `area: do x` as the subject, at most 75 characters. Then say why the change is made, and
  after that what it does, wrapped at 72.
- Write for a reader who has this repository and nothing else. Name no step of a plan, no file that
  git does not track, and nothing that was said in a conversation.
- One logical change to a commit. Do not add a `Signed-off-by` line.
- End with `Co-Authored-By: <your model and version> <noreply@your-maker>`. Name the model, not the
  tool that runs it.
