# Contributing

Contributions are welcome. Follow the repository standards and naming conventions below before opening a pull request.

## Repository & Build Standards

1. **Use C++20 consistently (and C23 for C code).** Avoid compiler-specific extensions unless strictly required, guarded, and documented.
2. **Keep public headers in `include/<project>/`.** Replace `<project>` with the repository's name. Keep internal implementation headers alongside source files in `src/`.
3. **Keep third-party dependencies in `external/` as Git submodules.** Do not vendor copies directly into `src/` or edit submodule sources in place.
4. **Build with the intended backend enabled.** Verify your change against the repository's target graphics, platform, or runtime backend before submitting.
5. **Include reproducible steps.** For rendering, input, simulation/ECS, or UI changes, list the exact steps (and attach logs or screenshots where useful) to reproduce and verify the behavior.
6. **Follow repository tooling.** Run configured linters and formatters (such as `.clang-tidy`) before pushing.

## Naming & Style Guide

Apply these conventions to all new code and keep naming consistent within any file you edit.

| Element | Case | Examples |
| :--- | :--- | :--- |
| **Files & folders** | `snake_case` | `entity_manager.hpp`, `file_reader.cpp`, `core_utils/` |
| **Classes, structs, enums** | `PascalCase` | `EntityManager`, `ConfigLoader`, `LoadState` |
| **Enum values (`enum class`)** | `PascalCase` | `LoadState::Pending`, `LogLevel::Warning` |
| **Methods & functions (C++)** | `camelCase` | `loadConfig()`, `createEntity()`, `resetState()` |
| **Private member variables** | `m_camelCase` | `m_items`, `m_nextId`, `m_cacheLimit` |
| **Locals & parameters** | `camelCase` | `deltaTime`, `isReady`, `filePath` |
| **Public struct fields** | `snake_case` | `dir_path`, `max_speed`, `is_enabled` |
| **Constants & macros** | `SCREAMING_SNAKE_CASE` | `DEFAULT_TIMEOUT_MS`, `MAX_RETRY_COUNT` |
| **Config / serialized keys** | `snake_case` | `max_speed`, `is_enabled`, `window_width` |
| **C API / C-boundary code** | `snake_case` | `parser_init()`, `buffer_read()`, `raw_entry` |

### Key Rules

- **Public data vs. class state:** Plain data structs use `snake_case` fields without a prefix. Private and protected class members always use `m_camelCase`.
- **Types vs. values vs. actions:** `PascalCase` marks types and scoped enum values, `snake_case` marks passive data fields, and `camelCase` marks functions and methods—so `config.max_speed` and `config.isValid()` stay distinct at a glance.
- **1:1 config mapping:** Match configuration and serialization keys directly to struct field names in `snake_case` to avoid converting casing during parsing.
- **C boundary isolation:** Reserve `snake_case` function names for C23 headers and `extern "C"` ABI boundaries. Use `camelCase` for internal C++ helpers and local variables.
- **Constants:** Use `SCREAMING_SNAKE_CASE` for macros, `constexpr` constants, global/static constants, and C-style enum constants. Keep regular `const` local variables in `camelCase`, and avoid mixing in `kPascalCase` constants.

### Example (C++20)

```cpp
// include/<project>/item_config.hpp
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

constexpr uint32_t MAX_ITEM_COUNT = 1024;

enum class LoadState : uint8_t {
    Pending,
    Ready,
    Failed
};

// Plain data struct: snake_case fields
struct ItemConfig {
    std::string item_id;
    std::string display_name;
    double max_speed = 0.0;
    bool is_enabled = false;

    bool isValid() const {
        return !item_id.empty() && max_speed >= 0.0;
    }
};

class ItemRegistry {
    private:
        std::unordered_map<std::string, ItemConfig> m_items;
        uint32_t m_nextId{1};
        LoadState m_state = LoadState::Pending;

        bool validateConfig(const ItemConfig& config) const;

    public:
        bool addItem(ItemConfig config);
        const ItemConfig* findItem(const std::string& itemId) const;
};
```

Matching config file:

```txt
item_id: sample_item
display_name: Sample Item
max_speed: 42.5
is_enabled: true
```

### Working in Existing Code

- Do not mix repo-wide renames into feature pull requests.
- Follow this guide for new files and functions; clean up legacy mismatches in separate, dedicated commits.
- When editing an older file, keep surrounding style consistent unless you are intentionally migrating that file.

## Pull Request Checklist

- [ ] Targets C++20 (and C23 for C modules) cleanly with zero new warnings.
- [ ] Public headers live in `include/<project>/`.
- [ ] Third-party dependencies live in `external/` as submodules.
- [ ] Built and tested with the intended backend enabled.
- [ ] Reproducible steps included for rendering, input, ECS/simulation, or UI changes.
- [ ] Naming follows this guide (and passes `.clang-tidy` where configured).
