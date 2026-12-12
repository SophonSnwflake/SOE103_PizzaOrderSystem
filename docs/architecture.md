# Architecture

## Responsibilities

`Application` owns terminal prompts, menus, human-readable output and transaction
coordination. Business APIs accept data and return results; they do not prompt,
print success messages or save files themselves.

`Library/Business` groups the project's Account, Menu, Order and Statistics rules.
Deposits belong to Account, rather than Order. The `account_ui.c`, `menu_ui.c`,
`order_ui.c` and `statistics_ui.c` wrappers remain in Application.
Statistics is domain-specific because it understands orders, toppings and revenue;
it is not a generic algorithm module. `Library/Algorithm` contains integer-cent
pricing. `Library/Tools` contains CLI input helpers and reusable validators.
`Library/Common` contains the shared model, configuration limits and initial data.
Its `inc/`, `src/` and `storage/` directories are siblings. `Library/Common/storage`
has its own `inc/` and `src/` and handles file validation, snapshot replacement
and backups.
`Library/Agreement` is reserved; there is currently no protocol to implement there.

Each implementation includes its own module header and only the additional
interfaces it uses. Shared model headers must not include application/UI headers.
There is no replacement all-in-one `pizza.h`. The CMake target exposes module
include directories without global `include_directories()` settings.

## One transaction for checkout

1. Application keeps a copy of the database before a modifying operation.
2. The UI collects input and confirmation; business code checks the request.
3. Checkout changes the balance and adds the order in the same in-memory database.
4. Application requests one complete snapshot save.
5. Only after the save succeeds does Application report success. Cancellation or
   save failure restores the entire pre-operation memory copy.

An Account function must not independently save a debit while Order saves later.
Disk backups in storage are separate from the Application's in-memory rollback.

## Initialization and file compatibility

Default-data initialization lives in Common, rather than making storage call an
application menu module. All persisted structures keep their existing field types,
field ordering, array capacities and alignment expectations. Rearranging source
files is not a database-format change; changing these structures would be one.
The legacy layout remains explicitly represented by the storage implementation.

`run.cmd` uses `data/pizza.db` explicitly and never silently chooses between legacy
databases. Build products belong in the CMake build tree; live data does not.

## Verification

The root CMake graph builds a single static `pizza_core` library, the `pizza` CLI
and four C test executables (modules, account/menu, order and contracts). CTest also runs the Python black-box CLI suite.
A library is a compilation/linking boundary, not a reason to create mutually
referencing archives for each small business module. Assertions are deliberately
kept active for the C tests in Release builds.
