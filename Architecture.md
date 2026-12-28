# Quoin Architecture

## 1. Introduction

Quoin is a native, lightweight, modular development environment written in C++.

Its architecture separates application infrastructure, editing capabilities, language intelligence, build tools, debugging, user interface, external integrations, and platform-specific functionality.

The project prioritises:

- Lightweight implementation.
- Clear system responsibilities.
- Modular architecture.
- Maintainability.
- Reusable components.
- Well-defined public interfaces.
- Extensibility without unnecessary complexity.

Quoin uses a hybrid modular architecture. Its essential systems are initially compiled into a single library, while the architecture leaves room for dynamically loaded extensions in the future.

---

## 2. Repository Structure

```text
Quoin/
│
├── AGENTS.md
├── Architecture.md
├── LICENSE
├── README.md
├── NewTask.md
│
├── CMakeLists.txt
│
├── Code/
│   ├── CMakeLists.txt
│   ├── PCH/
│   │   └── PCH.h
│   │
│   ├── Core/
│   ├── Editor/
│   ├── Language/
│   ├── Build/
│   ├── Debug/
│   ├── Interface/
│   ├── External/
│   ├── Platform/
│   │
│   └── Code.h
│
├── ThirdParty/
│
└── Sandbox/
    ├── CMakeLists.txt
    └── Main.cpp
```

This is the authoritative top-level organisation.

Additional subsystems, source files, tests, and supporting directories may be introduced when necessary, provided they respect the architectural rules.

### 2.1 Root Directory

The repository root contains project-wide documentation, configuration, and build orchestration.

| File / Directory | Responsibility |
|---|---|
| AGENTS.md | Mandatory contributor and agent instructions. |
| Architecture.md | Authoritative architecture documentation. |
| LICENSE | Project licence and third-party licensing information. |
| README.md | Project introduction and usage information. |
| NewTask.md | Current task specification. |
| CMakeLists.txt | Root CMake configuration and build orchestration. |
| Code/ | All Quoin-owned implementation. |
| ThirdParty/ | Third-party dependencies and externally maintained source. |
| Sandbox/ | Standalone development and testing executable. |

---

## 3. Code — Main Library

`Code/` contains the complete Quoin-owned implementation.

It is compiled as a **static C++ library** initially.

The library is the main product foundation. It must not contain the application's sandbox entry point.

### 3.1 Code Directory Rules

`Code/` is treated as a system main directory.

**No source or header files may exist directly inside `Code/`, except for `Code.h`.**

The only permitted root-level source header is:

```text
Code/Code.h
```

All implementation must reside inside its respective systems and subsystems.

The `PCH/` directory is a dedicated infrastructure directory and is not a system.

### 3.2 Code Umbrella Header

`Code/Code.h` is the main public entry point to the entire Quoin library.

It aggregates the umbrella headers of every system.

Example:

```cpp
#pragma once

#include "PCH/PCH.h"

#include "Core/Core.h"
#include "Editor/Editor.h"
#include "Language/Language.h"
#include "Build/Build.h"
#include "Debug/Debug.h"
#include "Interface/Interface.h"
#include "External/External.h"
#include "Platform/Platform.h"
```

The actual header must remain synchronised with the systems that exist.

Sandbox and other consumers of the library must access Quoin's system APIs through:

```cpp
#include <Code/Code.h>
```

They must not individually include system headers.

---

## 4. Systems and Responsibilities

All systems reside inside `Code/`.

Every system has its own subsystem directories and one public umbrella header.

### 4.1 Core

**Purpose:** Provide the fundamental infrastructure required by the entire application.

```text
Core/
├── Application/
├── Events/
├── Services/
├── Project/
├── Plugins/
├── Configuration/
├── Workspace/
└── Core.h
```

| Subsystem | Responsibility |
|---|---|
| Application | Application lifecycle, startup, shutdown, and coordination. |
| Events | Event definitions, dispatching, and subscriptions. |
| Services | Service registration, discovery, and access. |
| Project | Project creation, loading, saving, and metadata. |
| Plugins | Plugin registration, lifecycle, and management. |
| Configuration | Application settings and preferences. |
| Workspace | Workspace state, open projects, layouts, and sessions. |

Core is the foundation of Quoin. Other systems may depend on Core, but Core must not depend on higher-level systems.

### 4.2 Editor

**Purpose:** Provide language-independent code-editing capabilities.

```text
Editor/
├── TextEditor/
├── Documents/
├── Syntax/
├── Completion/
├── Navigation/
├── Diagnostics/
├── Commands/
└── Editor.h
```

| Subsystem | Responsibility |
|---|---|
| TextEditor | Text editing, cursor management, and selections. |
| Documents | Document lifecycle, buffers, and document state. |
| Syntax | Syntax highlighting infrastructure. |
| Completion | Completion presentation and integration. |
| Navigation | Document and symbol navigation. |
| Diagnostics | Displaying errors, warnings, and information. |
| Commands | Editor commands and keyboard actions. |

### 4.3 Language

**Purpose:** Provide programming-language integration and language intelligence.

```text
Language/
├── Registry/
├── Services/
├── Detection/
├── API/
└── Language.h
```

| Subsystem | Responsibility |
|---|---|
| Registry | Registration and discovery of supported languages. |
| Services | Language intelligence and semantic analysis. |
| Detection | Language identification and detection. |
| API | Interfaces and contracts for language implementations. |

### 4.4 Build

**Purpose:** Manage compilation and project build operations.

```text
Build/
├── System/
├── Compiler/
├── CMake/
├── Profiles/
└── Build.h
```

| Subsystem | Responsibility |
|---|---|
| System | Build orchestration and result management. |
| Compiler | Compiler discovery and integration. |
| CMake | CMake project configuration and integration. |
| Profiles | Debug, Release, and other build configurations. |

### 4.5 Debug

**Purpose:** Provide debugging capabilities and manage debugging sessions.

```text
Debug/
├── Interface/
├── Breakpoints/
├── CallStack/
├── Variables/
├── Sessions/
└── Debug.h
```

| Subsystem | Responsibility |
|---|---|
| Interface | Debugger integration contracts. |
| Breakpoints | Breakpoint management. |
| CallStack | Call-stack retrieval and representation. |
| Variables | Variable and expression inspection. |
| Sessions | Debug-session lifecycle and state. |

### 4.6 Interface

**Purpose:** Provide the graphical user interface and visual interaction layer.

```text
Interface/
├── Window/
├── Explorer/
├── Tabs/
├── Terminal/
├── Output/
├── Panels/
└── Interface.h
```

| Subsystem | Responsibility |
|---|---|
| Window | Main application window and window management. |
| Explorer | Project and filesystem navigation. |
| Tabs | Editor tab presentation and management. |
| Terminal | Integrated terminal interface. |
| Output | Build output, logs, and messages. |
| Panels | Dockable panels and application layouts. |

Interface presents functionality owned by other systems. It must not take ownership of their underlying responsibilities.

### 4.7 External

**Purpose:** Host integrations with external tools, extensions, and third-party functionality.

```text
External/
├── LanguagePlugins/
├── ToolIntegrations/
└── External.h
```

| Subsystem | Responsibility |
|---|---|
| LanguagePlugins | External language implementations and integrations. |
| ToolIntegrations | External development tools and services. |

### 4.8 Platform

**Purpose:** Isolate operating-system-specific functionality behind consistent interfaces.

```text
Platform/
├── Filesystem/
├── Process/
├── OperatingSystem/
├── Dialogs/
└── Platform.h
```

| Subsystem | Responsibility |
|---|---|
| Filesystem | Filesystem operations and path handling. |
| Process | Process creation, execution, and management. |
| OperatingSystem | OS detection and platform-specific services. |
| Dialogs | Native file, folder, and system dialogs. |

---

## 5. Precompiled Headers (PCH)

Quoin uses a central precompiled header.

Location:

```text
Code/PCH/PCH.h
```

**All Quoin-owned source and header files must use the central PCH instead of directly including standard C++ library headers.**

The PCH must contain the standard library headers commonly required throughout the project.

Examples include:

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

The actual list should be expanded or reduced based on real project requirements.

The PCH must not become a dumping ground for project headers or unnecessary third-party dependencies.

It must contain commonly used standard headers only.

### 5.1 PCH Usage

Every Quoin-owned `.h` and `.cpp` file must include the PCH first:

```cpp
#include <PCH/PCH.h>
```

No direct standard-library includes are permitted elsewhere in Quoin-owned source or header files.

Incorrect:

```cpp
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
#include <cmath>
```

Correct:

```cpp
#include <PCH/PCH.h>
```

This requirement also applies to Sandbox.

CMake must configure the PCH using `target_precompile_headers` for the relevant targets.

The PCH must be available through the appropriate include directories.

### 5.2 Exceptions

Third-party headers may be included normally.

Examples:

```cpp
#include <spdlog/spdlog.h>
#include <imgui.h>
#include <SDL3/SDL.h>
```

System headers belonging to another Quoin system must use that system's umbrella header.

Internal headers belonging to the same system may be included explicitly.

The PCH does not replace these inclusion rules.

---

## 6. Umbrella Header Architecture

Every system exposes exactly one primary umbrella header at the root of its system directory.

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

Each system umbrella aggregates its public subsystem headers.

`Code/Code.h` aggregates all system umbrellas.

### 6.1 Cross-System Inclusion

Cross-system inclusion must always use the destination system's umbrella header.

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

### 6.2 Same-System Inclusion

Direct inclusion between subsystem headers belonging to the same system is permitted.

For example, a Core subsystem may directly include another Core subsystem's header when necessary.

Avoid unnecessary dependencies and circular includes.

### 6.3 Sandbox Inclusion

Sandbox accesses Quoin through the complete library umbrella:

```cpp
#include <PCH/PCH.h>
#include <Code/Code.h>
```

It must not include individual system umbrellas or internal subsystem headers.

---

## 7. Sandbox

**Purpose:** Provide an independent executable for developing, exercising, and testing the Quoin library.

Structure:

```text
Sandbox/
├── CMakeLists.txt
└── Main.cpp
```

`Sandbox/Main.cpp` is the executable entry point.

Example:

```cpp
#include <PCH/PCH.h>
#include <Code/Code.h>

int main()
{
    return 0;
}
```

Sandbox must link against the `Code` library.

It must not compile Quoin's implementation source files independently or duplicate library implementations.

Sandbox may contain additional subdirectories and source files when required for meaningful testing, demonstrations, or development experiments. Its root-level `Main.cpp` remains the entry point.

Sandbox is a development and testing environment, not a replacement for the actual application.

---

## 8. ThirdParty

All third-party dependencies, vendored repositories, and Git submodules must reside inside:

```text
ThirdParty/
```

Examples include:

- SDL3.
- Dear ImGui.
- spdlog.
- Other external libraries.
- Externally maintained components.

Third-party code must not be scattered throughout `Code/`.

Every externally sourced component must be documented in the root `LICENSE`, including its origin, version, licence, and applicable notices.

See `AGENTS.md` for mandatory licensing requirements.

---

## 9. CMake Build Architecture

There must be exactly three primary CMake entry-point files:

```text
CMakeLists.txt
Code/CMakeLists.txt
Sandbox/CMakeLists.txt
```

### 9.1 Root CMakeLists.txt

The root CMake file is responsible for:

- Project configuration.
- C++ standard configuration.
- Global build options.
- Adding the Code subdirectory.
- Adding the Sandbox subdirectory.
- Project-wide build orchestration.

### 9.2 Code/CMakeLists.txt

Responsible for:

- Creating the Quoin library target.
- Collecting system implementation files.
- Configuring public include directories.
- Configuring the PCH.
- Linking required third-party dependencies.
- Configuring compiler and platform options.

The initial library target should be a static library.

A suitable target name is:

```text
QuoinCode
```

### 9.3 Sandbox/CMakeLists.txt

Responsible for:

- Creating the Sandbox executable.
- Configuring its PCH.
- Linking against `QuoinCode`.
- Configuring Sandbox-specific build options.

Sandbox must not independently rebuild or duplicate Code's implementation.

### 9.4 Build Relationship

```text
             Root CMakeLists.txt
                      |
             ---------------------
             |                   |
       Code/CMakeLists.txt   Sandbox/CMakeLists.txt
             |                   |
       Static Library         Executable
        QuoinCode                 |
             |                   |
             +-------------------+
                Links against
```

The build system must ensure that Sandbox can access the public Quoin API through the library.

---

## 10. Naming Convention

Quoin uses **PascalCase** for project-owned naming.

This applies to system directories, subsystem directories, project-owned source and header filenames, classes, structures, enumerations, and other project-owned identifiers.

Examples:

```text
Core/
TextEditor/
Application.h
Application.cpp
ProjectManager.h
```

```cpp
class ApplicationManager;
class ProjectManager;
struct WindowConfiguration;
enum class ApplicationState;
```

Special filenames required by tools or conventions remain unchanged:

- `CMakeLists.txt`
- `PCH.h`
- `README.md`
- `AGENTS.md`
- `Architecture.md`
- `NewTask.md`
- `LICENSE`

Do not rename third-party files or identifiers simply to force Quoin's naming convention onto external code.

---

## 11. System Boundaries and Architectural Evolution

Each system must own its responsibilities.

- Core provides foundational infrastructure.
- Editor provides language-independent editing.
- Language provides language integration.
- Build manages compilation.
- Debug manages debugging.
- Interface presents application functionality.
- External manages external integrations.
- Platform abstracts operating-system functionality.

Avoid duplicated functionality and unnecessary coupling.

New systems must follow the same directory, umbrella-header, PCH, and naming conventions.

Quoin must evolve through practical implementation rather than speculative infrastructure.

Dynamic module loading may be introduced later when a concrete requirement justifies it. The initial static library architecture must not prevent that future evolution.

Third-Party Dependency Integration
- Prefer using third-party libraries through their headers rather than compiling their entire source code into Quoin.
- Explicitly include only the required third-party headers and link against an available prebuilt library when linking is necessary.
- Do not build or compile an entire third-party library from source unless absolutely required by the dependency or explicitly authorised.
- Avoid unnecessary compilation time, memory consumption, and build complexity.
- Keep third-party dependencies isolated under ThirdParty/ and configure their include paths and linking through CMake.
- Never copy third-party implementation files into Quoin's own Code/ directories.
Important: Header-only libraries are fine to include directly. For compiled libraries, prefer prebuilt binaries or system-installed packages over rebuilding them.

This keeps Quoin's build lightweight, especially on low-resource machines.
