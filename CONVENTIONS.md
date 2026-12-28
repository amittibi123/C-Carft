# C-Craft Coding Conventions

This document describes the conventions observed in the existing C-Craft codebase. New code and documentation should follow these rules unless a module already has an established interface that must remain compatible.

## Language and layout
- Use standard C and keep platform/library dependencies explicit in the relevant headers.
- Use four spaces for each indentation level; do not use tabs for indentation.
- Place opening braces for functions and control-flow blocks on the next line, matching the prevailing K&R-style layout used by the project.
- Keep one statement per line and use braces for multi-line control-flow bodies.
- Separate logical sections with a blank line. Use short section comments where they make a long file easier to navigate.
- Keep lines readable; wrap long parameter lists and function calls across multiple lines.

## Naming
- Use `snake_case` for functions and file-local helper functions (for example, `world_get_block_at_locked`).
- Use `PascalCase` for struct and enum type names (for example, `World`, `BlockType`).
- Use `UPPER_SNAKE_CASE` for macros and enum constants (for example, `CHANK_SIZE`, `BLOCK_AIR`).
- Existing struct fields and local variables predominantly use `camelCase` (for example, `movementSpeed`, `screenWidth`). Follow this convention for new fields and local variables.
- Preserve established public names, even when an older name contains a spelling inconsistency. Renaming public symbols can break callers and is outside a documentation-only cleanup.

## Types and declarations
- Prefer explicit standard types from `<stdbool.h>`, `<stddef.h>`, and `<stdint.h>` where appropriate.
- Use `const` for pointers to data that a function does not modify.
- Put public declarations in the corresponding header and keep implementation details `static` in the source file.
- Use include guards named after the header, in uppercase with underscores.
- Include only the headers required by the declarations in a header; include implementation-only dependencies in the source file when possible.
- Keep enum values stable when their numeric values are used for indexing, serialization, or correspondence with another enum. Add new values before the relevant count sentinel only when the mapping rules permit it.

## Structs and ownership
- Document the purpose of each struct and each member.
- Document ownership and lifetime for pointers, allocated resources, locks, and handles.
- When a struct is used as a base type through its first member, keep that member first and document the layout requirement. Do not reorder such fields.
- Keep initialization and cleanup responsibilities clear; pair resource creation with the matching cleanup function.

## Functions and documentation
- Add a documentation comment immediately above every function declaration or definition.
- Explain the function's purpose, each parameter, and its return value. For `void` functions, explicitly state that there is no return value and describe any side effects.
- State important preconditions, lock requirements, ownership rules, units, and failure behavior where relevant.
- Use `@param` and `@return` tags consistently for Doxygen-compatible documentation.
- Avoid comments that merely repeat the function name; describe what the function actually does.

## Comments
- Write comments in English for consistency across the codebase.
- Explain intent, invariants, non-obvious behavior, and constraints rather than narrating obvious statements.
- Keep comments accurate when code changes. Do not leave temporary notes such as `//overwrite` or `//Inherited` as substitutes for documentation.
- Do not change executable statements as part of a documentation-only change.

## Threading and locking
- Make lock ownership explicit in function documentation.
- Functions with a `_locked` suffix expect the caller to hold the appropriate lock unless their implementation states otherwise.
- Keep lock and unlock operations paired on every control-flow path.
- Do not retain pointers into a shared collection beyond the lock's protected lifetime unless the collection guarantees their validity.

## Formatting and compatibility
- Keep function parameter names consistent between declarations and definitions.
- Avoid gratuitous renames, file moves, API changes, or formatting-only rewrites in documentation pull requests.
- Preserve existing behavior, data layout, enum ordering, serialized formats, and public interfaces.
- Run the project build after changes when the build environment is available; report clearly if it could not be run.
