# AGENTS.md

# Quoin — Agent Instructions

## 1. Project Introduction

Quoin is a native, lightweight, modular development environment written in C++.

Its implementation resides in the `Code/` library and is organised into independent systems with clearly defined responsibilities.

The project uses CMake, a central precompiled header, system umbrella headers, and a separate Sandbox executable.

All contributors and AI agents must follow these instructions.

**These rules are mandatory. They are not suggestions.**

Before starting any task, read:

1. `AGENTS.md`
2. `Architecture.md`
3. `NewTask.md`

Also inspect additional documentation relevant to the assigned task.

---

## 2. Architecture Compliance

`Architecture.md` is the authoritative description of Quoin's architecture.

Every implementation must respect:

- System responsibilities.
- Subsystem boundaries.
- Directory organisation.
- Umbrella-header conventions.
- PCH requirements.
- CMake target boundaries.
- Dependency direction.
- PascalCase naming.
- Sandbox and library separation.

Do not introduce architectural changes merely because another approach seems more convenient.

If a genuine architectural change is necessary, explain its justification and document the proposed change before implementing it.

---

## 3. Mandatory Repository Structure

The repository must follow the organisation established in `Architecture.md`.

The root must contain:

```text
Quoin/
├── AGENTS.md
├── Architecture.md
├── LICENSE
├── README.md
├── NewTask.md
├── CMakeLists.txt
├── Code/
│   ├── CMakeLists.txt
│   ├── PCH/
│   ├── Core/
│   ├── Editor/
│   ├── Language/
│   ├── Build/
│   ├── Debug/
│   ├── Interface/
│   ├── External/
│   ├── Platform/
│   └── Code.h
├── ThirdParty/
└── Sandbox/
    ├── CMakeLists.txt
    └── Main.cpp
```

Additional files and subdirectories are permitted when they respect the architecture.

### 3.1 System Main Folder Rule

**ABSOLUTELY NO SOURCE OR HEADER FILES MAY EXIST DIRECTLY INSIDE A SYSTEM MAIN DIRECTORY EXCEPT FOR ITS UMBRELLA HEADER.**

This applies to every current and future system.

Example:

```text
Code/Core/
├── Application/
├── Events/
├── Services/
├── Project/
├── Plugins/
├── Configuration/
├── Workspace/
└── Core.h
```

Valid:

```text
Code/Core/Application/Application.h
Code/Core/Application/Application.cpp
Code/Core/Events/Event.h
Code/Core/Events/Event.cpp
Code/Core/Core.h
```

Invalid:

```text
Code/Core/Application.h
Code/Core/Application.cpp
Code/Core/Event.h
Code/Core/Utility.cpp
```

The only permitted source-level file directly inside `Code/Core/` is `Core.h`.

This rule applies to:

- Core/
- Editor/
- Language/
- Build/
- Debug/
- Interface/
- External/
- Platform/
- All future system directories.

### 3.2 Code Directory Rule

`Code/` is also treated as a system main directory.

**No source or header files may exist directly inside `Code/`, except for `Code.h`.**

Correct:

```text
Code/
├── PCH/
├── Core/
├── Editor/
├── Language/
├── Build/
├── Debug/
├── Interface/
├── External/
├── Platform/
├── CMakeLists.txt
└── Code.h
```

`Code/CMakeLists.txt` is a required build-configuration exception, not a source or header file.

The PCH must reside in `Code/PCH/`.

Do not place arbitrary classes, implementations, or headers directly inside `Code/`.

---

## 4. Umbrella Headers — STRICT

Every system must expose exactly one primary umbrella header at the root of its system directory.

Examples:

```text
Code/Core/Core.h
Code/Editor/Editor.h
Code/Language/Language.h
Code/Build/Build.h
Code/Debug/Debug.h
Code/Interface/Interface.h
Code/External/External.h
Code/Platform/Platform.h
```

Each umbrella header must aggregate its system's public headers.

### 4.1 Code Umbrella

`Code/Code.h` is the umbrella for the entire Quoin library.

It must include every system umbrella:

```cpp
#include "Core/Core.h"
#include "Editor/Editor.h"
#include "Language/Language.h"
#include "Build/Build.h"
#include "Debug/Debug.h"
#include "Interface/Interface.h"
#include "External/External.h"
#include "Platform/Platform.h"
```

It must remain synchronised with the actual systems.

### 4.2 Cross-System Inclusion

**Cross-system source and header files must never directly include individual headers from another system.**

They must include the destination system's umbrella header.

Correct:

```cpp
#include <PCH/PCH.h>
#include <Core/Core.h>
```

Incorrect:

```cpp
#include <PCH/PCH.h>
#include <Core/Application/Application.h>
```

For example, if `Interface/Explorer/Explorer.cpp` requires Core functionality, it must include:

```cpp
#include <Core/Core.h>
```

It must not include individual Core subsystem headers.

### 4.3 Same-System Inclusion

Direct inclusion between subsystem headers belonging to the same system is permitted.

For example, Core/Application may explicitly include a header from Core/Events when necessary.

Avoid unnecessary dependencies and circular includes.

### 4.4 Code Consumption

Sandbox and external consumers of Quoin must access the library through:

```cpp
#include <PCH/PCH.h>
#include <Code/Code.h>
```

They must not bypass `Code/Code.h` to include individual system umbrellas or internal headers.

### 4.5 Maintenance

Whenever a public header is created, removed, or reorganised:

1. Update the relevant system umbrella.
2. Update `Code/Code.h` when necessary.
3. Verify the include paths.
4. Check for circular dependencies.
5. Verify that public headers are accessible through their umbrellas.
6. Test the umbrella independently.

Outdated umbrella headers are not acceptable.

---

## 5. Central Precompiled Header — ABSOLUTELY MANDATORY

Quoin uses one central PCH:

```text
Code/PCH/PCH.h
```

**No Quoin-owned source or header file may directly include standard C++ library headers. All standard library headers must be included through `PCH.h`.**

This is a mandatory project-wide rule.

The PCH should contain the standard headers commonly needed by the project, including but not limited to:

```cpp
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
```

The list must be maintained according to actual project requirements.

### 5.1 Mandatory Inclusion Order

Every Quoin-owned `.h` and `.cpp` file must follow this general order:

```cpp
#include <PCH/PCH.h>

// Required system umbrella.
// Explicit subsystem headers are permitted only within the same system.

// Third-party headers.
```

Example:

```cpp
#include <PCH/PCH.h>

#include <Core/Core.h>

#include <spdlog/spdlog.h>
#include <imgui.h>
```

A file may omit an unnecessary system umbrella or third-party include, but it must not omit the PCH.

### 5.2 Forbidden Standard Includes

These are forbidden in Quoin-owned files outside `PCH.h`:

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cmath>
#include <memory>
```

Even if a file uses only one standard header, it must obtain it through the central PCH.

Do not create local or subsystem-specific standard-library header collections.

### 5.3 Permitted Includes

The following remain permitted:

- The central PCH.
- The destination system's umbrella header.
- Explicit subsystem headers from the same system.
- Third-party headers.
- Platform SDK headers when required and properly isolated.

Examples:

```cpp
#include <PCH/PCH.h>
#include <Core/Core.h>
#include <spdlog/spdlog.h>
#include <imgui.h>
#include <SDL3/SDL.h>
```

Third-party headers do not need to be added to PCH merely because they are used.

### 5.4 PCH Configuration

CMake must configure the PCH for both the Code library and Sandbox using `target_precompile_headers`.

All project-owned source and header files must be able to resolve the PCH include path.

Do not configure the PCH in a way that makes it available only to selected source files.

The PCH must not contain project-owned system headers or become a substitute for the umbrella architecture.

---

## 6. ThirdParty Management

**All third-party dependencies, vendored repositories, and Git submodules must be placed inside `ThirdParty/`.**

Examples include:

- SDL3.
- Dear ImGui.
- spdlog.
- External libraries.
- Cloned repositories.
- Git submodules.
- Other externally maintained components.

Do not scatter third-party source code throughout `Code/`.

Do not duplicate a dependency already present in the repository.

Before introducing a dependency:

1. Check whether it already exists.
2. Check whether an existing integration can be reused.
3. Identify its licence.
4. Verify compatibility with Quoin's distribution requirements.
5. Document it in `LICENSE`.
6. Integrate it through CMake appropriately.

Do not introduce a dependency simply because it is convenient.

Third-Party Dependency Integration
- Prefer using third-party libraries through their headers rather than compiling their entire source code into Quoin.
- Explicitly include only the required third-party headers and link against an available prebuilt library when linking is necessary.
- Do not build or compile an entire third-party library from source unless absolutely required by the dependency or explicitly authorised.
- Avoid unnecessary compilation time, memory consumption, and build complexity.
- Keep third-party dependencies isolated under ThirdParty/ and configure their include paths and linking through CMake.
- Never copy third-party implementation files into Quoin's own Code/ directories.
Important: Header-only libraries are fine to include directly. For compiled libraries, prefer prebuilt binaries or system-installed packages over rebuilding them.

This keeps Quoin's build lightweight, especially on low-resource machines.

---

## 7. CMake Architecture

There must be three primary CMake configuration files:

```text
CMakeLists.txt
Code/CMakeLists.txt
Sandbox/CMakeLists.txt
```

### 7.1 Root CMake

The root `CMakeLists.txt` must:

- Declare the project.
- Configure the required C++ standard.
- Define project-wide build options.
- Add the Code directory.
- Add the Sandbox directory.
- Coordinate the overall build.

### 7.2 Code CMake

`Code/CMakeLists.txt` must:

- Define the `QuoinCode` library target.
- Compile Quoin-owned system implementations.
- Configure include directories.
- Configure the central PCH.
- Link necessary third-party dependencies.
- Apply suitable compiler and platform settings.

### 7.3 Sandbox CMake

`Sandbox/CMakeLists.txt` must:

- Define the Sandbox executable.
- Compile `Main.cpp` and any additional Sandbox implementation files.
- Configure the central PCH.
- Link against `QuoinCode`.
- Configure Sandbox-specific settings.

### 7.4 Library Type

**The initial Code library must be a static library.**

Use the CMake target:

```text
QuoinCode
```

Sandbox must link against this target rather than compiling Code's source files independently.

Do not change the library to shared or introduce runtime module loading without an explicit architectural decision or task requirement.

---

## 8. Sandbox Requirements

Sandbox is a separate executable for testing, experimenting with, and exercising Quoin's library.

It must contain:

```text
Sandbox/
├── CMakeLists.txt
└── Main.cpp
```

Its initial entry point must include:

```cpp
#include <PCH/PCH.h>
#include <Code/Code.h>

int main()
{
    return 0;
}
```

Sandbox must:

- Link against `QuoinCode`.
- Use the central PCH.
- Access Quoin through `Code/Code.h`.
- Avoid duplicating library implementations.
- Contain experiments and tests relevant to its development purpose.

Sandbox may gain additional subdirectories and source files when necessary.

Do not turn Sandbox into an alternative implementation of Quoin's systems.

---

## 9. PascalCase Naming

Use PascalCase for all project-owned naming, including:

- System directories.
- Subsystem directories.
- Source filenames.
- Header filenames.
- Classes.
- Structures.
- Enumerations.
- Project-owned functions and variables.

Examples:

```text
Application/
ProjectManager.h
ProjectManager.cpp
```

```cpp
class ProjectManager;
struct WindowConfiguration;
enum class ApplicationState;
```

Mandatory filenames and tool conventions remain unchanged, including:

- `CMakeLists.txt`
- `PCH.h`
- `README.md`
- `AGENTS.md`
- `Architecture.md`
- `NewTask.md`
- `LICENSE`

Never rename third-party files or identifiers simply to enforce Quoin naming conventions.

---

## 10. Repository Inspection

Before implementing anything, inspect the repository.

You must:

1. Inspect the directory structure.
2. Inspect relevant source and header files.
3. Read the relevant documentation.
4. Understand existing interfaces and dependencies.
5. Inspect all relevant CMake configuration.
6. Identify existing implementations related to the task.
7. Check the current Git status and branch.

Never assume a class, function, feature, or utility does not exist before checking.

Do not create duplicate implementations.

Do not replace working implementations without a valid reason.

---

## 11. Code Reuse and Implementation Discipline

Follow these rules:

- Reuse existing implementations whenever appropriate.
- Extend existing functionality instead of duplicating it.
- Avoid unnecessary abstractions.
- Avoid speculative systems.
- Do not introduce dependencies without justification.
- Do not create unnecessary files.
- Preserve existing coding conventions.
- Keep classes and functions focused.
- Avoid circular dependencies.
- Keep implementation lightweight.
- Respect the system that owns each responsibility.
- Do not bypass umbrella headers.
- Do not bypass the central PCH.

Do not rewrite an entire subsystem to implement a small feature.

Only modify what is necessary to complete the assigned task.

---

## 12. Task Scope

`NewTask.md` defines the currently assigned task.

You must:

1. Read the entire task specification.
2. Identify its objectives.
3. Understand its scope.
4. Identify required deliverables.
5. Identify acceptance criteria.
6. Inspect relevant existing code.
7. Implement only what the task requires.

Do not silently expand the task.

Do not skip required deliverables.

Do not overwrite `NewTask.md` unless explicitly instructed.

If the task is incomplete, contradictory, or architecturally impossible, explain the issue before proceeding.

---

## 13. Git Branching and Contribution Workflow

**Every task must be completed in its own separate Git branch.**

Never implement a task directly on `main`.

### 13.1 Starting a Task

Before making changes:

1. Inspect `git status`.
2. Ensure the working tree is clean.
3. Switch to the latest `main`.
4. Fetch the latest remote changes.
5. Synchronise local `main` with `origin/main`.
6. Create a descriptive branch of your choice.

Example:

```bash
git switch main
git fetch origin
git pull --ff-only origin main
git switch -c feature/descriptive-name
```

### 13.2 During Implementation

- Commit changes regularly.
- Use meaningful commit messages.
- Keep commits focused.
- Push the working branch to GitHub regularly.
- Do not accumulate the entire task into one unexplained commit.

Agents have permission to push to GitHub.

Never force-push shared branches or rewrite shared history without explicit authorisation.

### 13.3 Testing and Stability

Before merging:

1. Build the affected targets.
2. Run relevant tests.
3. Verify implemented functionality.
4. Check compilation errors and warnings.
5. Inspect the final diff.
6. Check for unrelated modifications.
7. Verify directory organisation.
8. Verify umbrella headers.
9. Verify PCH usage.
10. Verify cross-system inclusion rules.
11. Verify CMake target relationships.
12. Ensure acceptance criteria are satisfied.

Do not claim tests passed if they were not executed.

Clearly report anything that could not be tested.

### 13.4 Merging

After successful implementation and verification:

1. Push the completed branch.
2. Synchronise `main` with the latest remote state.
3. Merge the completed branch into `main`.
4. Resolve conflicts carefully.
5. Verify the merged result.
6. Push the updated `main` to GitHub.
7. Delete the completed branch locally and remotely.

Never merge untested or unstable work.

Never delete a branch if the merge has failed or the result has not been verified.

### 13.5 Final Repository State

After a successful task:

```text
main
```

The working tree must be clean.

The task branch must no longer exist locally or remotely.

The final checkout must be on `main`, synchronised with `origin/main`.

---

## 14. Commit Requirements and Final Report

Commit changes regularly throughout development.

Use meaningful messages such as:

```text
feat(core): introduce application lifecycle
feat(editor): implement document management
fix(build): resolve compiler discovery
refactor(interface): separate explorer components
test(core): add event system tests
```

The final merge commit must contain a comprehensive report of the completed task.

If the merge strategy does not create a merge commit, create an appropriate final documentation/report commit on `main`.

The report must contain:

- Task name.
- Implementation summary.
- What was completed.
- Important technical and architectural decisions.
- Every file created.
- Every file modified.
- Every file deleted.
- Tests performed and actual results.
- Build results.
- Known limitations.
- Unfinished work.

The report must accurately describe the actual merged changes.

Provide a final response summarising the task and linking to the relevant commit or pull request when available.

---

## 15. Third-Party Dependencies and Licensing

**Every third-party or externally sourced component introduced into Quoin must be documented in the root `LICENSE` file.**

This includes:

- External libraries.
- Cloned repositories.
- Git submodules.
- Copied or adapted source code.
- Third-party code snippets.
- External tools or bundled components.
- Other externally sourced assets or implementations.

For every applicable component, document:

1. Component name.
2. Version or commit reference.
3. Original author or copyright holder.
4. Original source or repository URL.
5. Applicable licence.
6. Required copyright and licence notices.
7. Modifications made, if applicable.
8. Redistribution conditions and restrictions.

Preserve required original licence texts and notices.

Do not assume publicly available code is free to copy.

Do not introduce components with incompatible or unclear licensing without investigation.

**Documentation does not replace permission to use third-party software.**

---

## 16. Quality and Maintenance

Every contribution must prioritise:

- Correctness.
- Maintainability.
- Architectural consistency.
- Readability.
- Lightweight implementation.
- Clear ownership.
- Appropriate testing.
- Long-term stability.

Do not invent functionality that already exists.

Do not implement features outside the assigned scope.

Do not leave the repository in a broken or undocumented state.

---

## 17. Completion Requirements

A task is not complete until:

- [ ] All task requirements are fulfilled.
- [ ] Architecture.md is respected.
- [ ] All files follow the directory rules.
- [ ] No forbidden files exist in system main directories.
- [ ] All umbrella headers are updated.
- [ ] Code/Code.h includes all system umbrellas.
- [ ] Cross-system includes use umbrella headers exclusively.
- [ ] Same-system explicit includes are used appropriately.
- [ ] All Quoin-owned source and header files use PCH.
- [ ] No direct standard-library includes exist outside PCH.h.
- [ ] Third-party dependencies are in ThirdParty/.
- [ ] Third-party licensing is documented.
- [ ] PascalCase naming is respected.
- [ ] CMake target relationships are correct.
- [ ] Sandbox links against QuoinCode.
- [ ] Existing functionality has been reused where appropriate.
- [ ] No unnecessary duplication has been introduced.
- [ ] Relevant builds and tests have passed.
- [ ] Changes have been committed regularly.
- [ ] The task branch has been pushed.
- [ ] The task has been merged into main.
- [ ] The merge has been verified.
- [ ] The task branch has been deleted locally and remotely.
- [ ] The final report has been committed.
- [ ] The working tree is clean.
- [ ] The final checkout is main.

**The final repository must be stable, clean, and ready for the next task.**

These instructions apply to every agent and every contribution, without exception.
