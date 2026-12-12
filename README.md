# SOE103 Pizza Ordering System

A C11 command-line teaching project: customer accounts, deposits, a multi-item
pizza cart, paid-order history, menu management, preparation status and sales
statistics. Application code handles interaction; Library code owns the reusable
business rules, validation, pricing and persistence.

## Structure

```text
SOE103/
|-- Application/                 # CLI menus and save/rollback coordination
|   |-- inc/
|   `-- src/
|
|-- Library/
|   |-- Business/
|   |   |-- Account/             # Accounts, authentication and balances
|   |   |   |-- inc/
|   |   |   `-- src/
|   |   |
|   |   |-- Menu/                # Menu records and availability rules
|   |   |   |-- inc/
|   |   |   `-- src/
|   |   |
|   |   |-- Order/               # Carts, checkout and preparation state
|   |   |   |-- inc/
|   |   |   `-- src/
|   |   |
|   |   `-- Statistics/          # Sales aggregation
|   |       |-- inc/
|   |       `-- src/
|   |
|   |-- Algorithm/               # Integer-cent pricing
|   |   |-- inc/
|   |   `-- src/
|   |
|   |-- Common/                  # Shared model, limits, default data and storage
|   |   |-- inc/
|   |   |-- src/
|   |   `-- storage/             # Binary snapshots and backup handling
|   |       |-- inc/
|   |       `-- src/
|   |
|   `-- Tools/                   # Input helpers and reusable validation
|       |-- inc/
|       `-- src/
|
`-- tests/                       # C unit/module tests and Python CLI tests
```

There is one root `CMakeLists.txt`; `pizza_core` is the Library static library and
`pizza` is the executable. See [architecture notes](docs/architecture.md).

## Code conventions

Public C interfaces use `Module_Action`, for example `Account_Create`,
`Order_Checkout` and `Storage_Save`. Private helpers and local variables use
lowerCamelCase; file-scope state uses an `s_` prefix. Function opening braces are
on the next line, control-statement braces are on the same line, and indentation
is four spaces. Comments and interface descriptions are in English. Persisted
model field names, types, ordering and capacities are unchanged.

## Build and test

Requirements: CMake 3.20+, a C11 compiler, and Python 3 when tests are enabled.
The examples use Ninja; install it or select another CMake generator.

GCC / MinGW-w64, from the project root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

PowerShell shortcut (the same CMake build, including tests):

```powershell
.\build.ps1 -Test
```

For MSVC, run in a Visual Studio Developer terminal and use a separate build tree:

```powershell
.\build.ps1 -Compiler cl -BuildDirectory build-msvc -Configuration Release -Test
```

To use the Visual Studio generator instead of Ninja, configure with
`cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64`, then build with
`cmake --build build-vs --config Release` and test with
`ctest --test-dir build-vs -C Release --output-on-failure`.

Executables are placed in `<build-directory>/bin`, including for multi-config
builds. Do not change compilers inside an existing build tree. C11 strict warnings
are enabled. The C test assertions remain enabled in Release builds.
`-DBUILD_TESTING=OFF` (or `build.ps1 -NoTests`) explicitly disables all tests and
removes the Python requirement; that is a build-only run, not a test result.
CTest registers `modules`, `account_menu`, `order`, `contracts` and `cli`. CLI tests use
isolated temporary databases, not the working application's database.

## Run and data

After the default `build` build, run `run.cmd` on Windows. It anchors the working
directory to the project root and explicitly opens `data/pizza.db`. The executable
also defaults to `data/pizza.db`, relative to its current working directory.
Alternatively, create `data` and pass the path yourself:

```sh
# From the project root; use the matching build tree if you selected another one.
./build/bin/pizza.exe data/pizza.db
```

On Linux/macOS the executable is `build/bin/pizza` (without `.exe`). A relative
database argument is relative to the current working directory, not the executable.
The database's parent directory must exist.

If `data/pizza.db` is absent but a legacy `pizza.db` or `build/pizza.db` exists,
`run.cmd` stops instead of silently opening an empty database. Close all instances,
choose the intended database, and **copy** it to `data/pizza.db`, keeping the old
file. If both legacy files exist, inspect them and choose explicitly. Do not
replace an existing `data/pizza.db` without preserving it first.

The first successful change creates the database. Later successful changes keep
the previous snapshot in `data/pizza.db.bak`; the first save has no previous file
to back up. A failed save rolls back the in-memory operation. Invalid database
files are rejected, not silently replaced or automatically restored from `.bak`.
To restore a backup, close the program, preserve the current file, then copy the
chosen backup to the database path.

## Quick demonstration

1. Register and note the generated account number.
2. Log in, deposit funds, select pizza combinations and confirm the cart.
3. Restart using the same database path and check order history.
4. Log in as manager and inspect preparation status and sales statistics.

The demo manager password is `admin123`, overridden by a nonempty
`PIZZA_MANAGER_PASSWORD` environment variable. `/back` cancels the whole current
operation (or logs out at a role menu); `/exit` discards unfinished work and exits.
Earlier successful saves remain on disk. These commands are reserved input values.

## Important limits

- Teaching/demo use only: no real payments. Account passwords are stored in plain
  text and terminal input is not hidden. Use fictional details and test passwords.
- Run only one instance per database. There is no multi-process locking.
- Snapshots contain C structure bytes; compatibility depends on the compiler/ABI
  and unchanged field types, ordering and array sizes. Preserve backups before
  changing builds. Supported legacy-format migration does not make files portable.
- Limits: 100 customer records, 64 menu records, 1,000 orders; up to 10 cart rows
  with 1-20 pizzas per row. Inactive records still occupy their original slots.
- The PDF report describes the current Application/Library architecture and CMake
  build. Its test results identify the configurations that were actually verified.
