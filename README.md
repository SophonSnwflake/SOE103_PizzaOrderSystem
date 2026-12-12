# SOE103 Pizza Ordering System

A C11 command-line pizza ordering system. Customers register, deposit money, order
pizza combinations and review their history. Managers maintain the menu, customer
records, preparation status and sales statistics. Data is stored in a local binary
snapshot with a previous-version backup.

## Build

GCC (Windows MinGW-w64):

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude src/*.c -o build/pizza.exe
```

MSVC Developer Command Prompt:

```bat
mkdir build
cl /nologo /std:c11 /W4 /WX /MT /D_CRT_SECURE_NO_WARNINGS /Iinclude src\*.c /Fe:build\pizza.exe /Fo:build\
```

The included `build/pizza.exe` was built with MSVC 14.50.35717 and is statically
linked against the C runtime.

## Run

```bat
build\pizza.exe
run.cmd
```

The default database is `pizza.db` in the current working directory. The manager
password is `admin123` unless `PIZZA_MANAGER_PASSWORD` is set. At any prompt,
`/back` cancels the current operation and `/exit` quits safely.

## Demo flow

1. Register an account and note the account number.
2. Log in, deposit money, and order one or more pizza combinations.
3. Review the cart summary and confirm payment.
4. Restart the program and check order history.
5. Log in as manager (`admin123`) and view sales statistics.

## C module tests

```sh
make test-modules
```

Or compile the tests directly:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/test_modules.c src/account.c src/menu.c src/pricing.c src/statistics.c src/utils.c -o build/test_modules.exe
build/test_modules.exe
```
