# Contributing

Thanks for helping with the port!

* Build with `cmake --preset <platform>` and keep `ctest` green.
* Run `vncc assets/script/TestScript-RU.txt --assets assets` before touching the
  script or assets — new warnings should be explainable.
* The script DSL is documented in [docs/SCRIPT_FORMAT.md](docs/SCRIPT_FORMAT.md).
  Do not change the dialogue text without a note in the PR; it is the original
  game's writing.
* Style: C++20, 2 spaces, `snake_case` functions, `PascalCase` types, no exceptions
  in the frame loop.
* Assets are CC0; new art must be original or compatibly licensed.
