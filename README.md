# SOE103 Pizza Ordering System — Baseline

面向 2026–27 SOE103 小组项目的 C11 命令行基线，供小组理解、测试和继续开发。
覆盖题目规定的业务范围。最终课程报告、真实小组贡献表仍需小组完成。

## 编译与运行

需要支持 C11 的 C 编译器，如 GCC（Windows 可用 MinGW-w64），测试需要 Python 3。

Windows PowerShell（先将 gcc 加入 PATH）：

```powershell
./build.ps1
./build/pizza.exe
# 可选：指定数据库路径，父文件夹必须已存在
./build/pizza.exe ./data/my-pizza.db
python tests/test_cli.py ./build/pizza.exe
```

GCC 通用命令（先创建 build 文件夹）：

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude src/*.c -o build/pizza.exe
python tests/test_cli.py build/pizza.exe
```

Linux/macOS 或使用带 make 的 shell：`make`、`make test`。
`.exe` 在非 Windows 系统只是文件名后缀，不改变本机可执行文件格式。

Visual Studio Developer Command Prompt（MSVC）：

```bat
mkdir build
cl /nologo /std:c11 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iinclude src\*.c /Fe:build\pizza.exe /Fo:build\
python tests\test_cli.py build\pizza.exe
```

默认数据库是**当前工作目录**的 `pizza.db`。不存在时加载初始菜单，第一次修改后创建文件。
数据库路径的父文件夹要先创建。启动时无法读取或发现损坏会报错退出，不会覆盖旧数据。

## 演示流程

1. 主菜单选 1 注册，记录自动生成的账号（首次为 `1001`），密码由自己设置。
2. 选 2，使用账号和密码登录；选 3 充值，例如 `100.00`。
3. 选 1 下单，依次选择饼底、尺寸、口味，再输入数量并确认付款。
4. 选 2 查看历史；退出并重新启动后数据仍在。
5. 主菜单选 3，输入演示店长密码 `admin123`，可管理菜单、顾客及查看统计。

可通过环境变量设置店长密码：

```powershell
$env:PIZZA_MANAGER_PASSWORD = 'your-demo-password'
./build/pizza.exe
```

**账户密码以明文保存在本地演示数据库，输入会回显；请只使用虚构信息和测试密码。**
这是单终端教学基线，没有真实支付、密码加密或多进程并发支持。

## 目录与模块

```text
include/pizza.h      共享结构体、容量上限、函数接口
src/main.c           主菜单、角色菜单、操作保存与失败回滚
src/account.c        注册、登录、顾客增删改
src/menu.c           默认菜单、菜单选项与价格维护
src/order.c          充值、下单、扣款、历史查询
src/statistics.c     总订单数、披萨销量、销售额、各口味销量
src/storage.c        数据校验、加载、临时文件写入后整体替换
src/utils.c          文本、整数、金额输入检查
tests/test_cli.py    使用临时数据库的端到端测试
docs/design.md       需求对应、菜单树、设计决策和分工建议
docs/testing.md      测试方法与人工检查清单
build.ps1            Windows GCC 编译脚本
Makefile             make 编译入口
```

## 基线规则与限制

- 一张订单包含一种自定义披萨，数量 1–20；可重复下单购买其他组合。
- 单价 = 饼底价 + 尺寸价 + 口味价；金额采用整数分存储，输入最多两位小数。
- 确认后立即从余额扣款并记录已支付订单；取消或余额不足不扣款、不创建订单。
- 历史订单保存当时的选项名称与价格。订单不删除，也不加入制作状态管理。
- 账户号、菜单选项 ID、订单号自动生成且不复用；删除采用停用标记。
- 有余额的顾客暂不允许删除，以免丢失充值款；删除零余额账户后历史销售仍保留。
- 菜单每个类别至少保留一个选项；新增、改名、改价、删除由店长完成。
- 统计采用累计已支付订单；口味销量按稳定选项 ID 汇总，显示当前名称。
- 支持 100 个累计顾客、64 个累计菜单选项和 1000 笔订单；已停用记录仍占容量。
- 单笔金额与账户余额上限为 1,000,000.00 个货币单位。
- 二进制数据库保存整个结构体快照，仅用于同一编译器/结构体布局；修改数据结构后应迁移数据或使用新的数据库路径。
- 保存失败会回滚本次内存修改，界面最后的“Changes saved”才表示保存成功。
- 同一个数据库一次只运行一个程序实例。可在关闭程序后复制数据库备份。

小组应结合课程要求核对、理解并修改代码，实际完成测试与分工记录后再准备最终提交。
