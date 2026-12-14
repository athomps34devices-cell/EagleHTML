# EagleHTML experimental test branch

This branch is based on `master` at the commit that added DOM node cloning.
It adds isolated experimental APIs and test scaffolding for the next development
pass. The existing public API and default build are intentionally left unchanged.

## Included work

1. **Tree traversal and navigation** — `include/eaglehtml/tree.h`, `src/tree.c`.
   Includes pre-order traversal, parent/child/sibling accessors, insertion before
   and after a reference child, and child replacement.
2. **Parser recovery helpers** — `include/eaglehtml/parser_recovery.h`,
   `src/parser_recovery.c`. Supplies common implied-close checks and a raw-text
   closing-tag scanner. These are helpers, not yet wired into `eh_parse`.
3. **Experimental serialization** — `include/eaglehtml/serialize_experimental.h`,
   `src/serialize_experimental.c`. Provides overflow-checked output growth,
   escaping, void-element handling, comment handling, and raw script/style text.
4. **Test scaffold** — `tests/test_tree_experimental.c`.

## Integration for local testing

Add `src/tree.c` to the `EagleHTML` target in CMake and include
`eaglehtml/tree.h` from the umbrella header if you want the tree API in the
normal public include set.

Add `src/parser_recovery.c` to CMake only when ready to test the recovery
helpers. The parser itself is not modified yet; integration needs tests against
the current tokenizer and stack behavior before changing production parsing.

Add `src/serialize_experimental.c` to CMake to build the experimental serializer.
It deliberately has a distinct symbol, `eh_node_to_html_experimental`, so it can
be tested alongside the current serializer without duplicate symbols.

Build the standalone tree test by adding an executable for
`tests/test_tree_experimental.c` and linking it against `EagleHTML`.

## Review notes

- These additions are experimental and are not a claim of full HTML5 parsing.
- Run the existing test suite first, then the experimental tree test.
- The traversal implementation uses a bounded internal stack; unusually deep
  trees should be tested and the traversal implementation upgraded before
  treating it as production-ready.
- Parser recovery helpers currently cover common list, paragraph, heading,
  option, and table row/cell closure patterns only.
- Existing allocator hooks are not yet threaded through the experimental
  serializer; it uses the C runtime allocator.
