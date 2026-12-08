# Decisions

## 2026-12-08: Catch2 over GoogleTest
Less boilerplate (`TEST_CASE` and `REQUIRE`), and it downloads easily via CMake FetchContent.
GoogleTest would work equally well; this was a preference, not a requirement.

## 2026-12-08: Run CI on both GCC and Clang
They warn about different things, and it shows the code isn't tied to one compiler.

## Open: `Column::sum` overflow
Summing small types (e.g. `int32_t`) can overflow, which is undefined behavior for signed
integers. Not decided yet: widen the accumulator, or check for overflow.