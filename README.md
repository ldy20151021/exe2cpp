# exe2cpp

把一个 Windows EXE 打包进**单个 C++ 源文件（.cpp）**；用 Dev-C++（或任意 Windows C++ 编译器）编译后，生成的程序会自动还原并运行原来的 EXE。

> **注意：这不是反编译器。** 它不会把机器码还原成 C++ 源码，而是把原 EXE 的原始字节作为字节数组内嵌进一个启动器（launcher）。运行时启动器把字节写回磁盘还原成 EXE，再启动它。原程序保持原样，因此**普通的 Windows 应用都可以被打包**。

## 工作原理

```
┌─────────────┐   exe2cpp.py    ┌──────────────────┐
│  myapp.exe  │ ─────────────▶ │  launcher.cpp   │
└─────────────┘   字节数组内嵌    │  (含 g_payload)  │
                                 └────────┬─────────┘
                                          │ Dev-C++ 编译
                                          ▼
                                 ┌──────────────────┐
                                 │ launcher.exe     │
                                 │ 释放 → 运行原程序  │
                                 └──────────────────┘
```

1. 打包器读取原 EXE 的全部字节，生成 `g_payload[]` 字节数组写入 `.cpp`。
2. 启动器模板负责：把内嵌字节写到临时目录（或自身同目录）→ 还原成 EXE → 透传命令行参数 → 启动并等待退出（可配置）→ 清理临时文件（可配置）。
3. 生成的 `.cpp` 只依赖 Win32 API 和 C 运行时，兼容 Dev-C++ 自带的老版本 GCC（C++98），不需要任何第三方库。

## 环境要求

- Windows 操作系统（被打包和编译后的程序均为 Windows PE）
- 打包器：Python 3（仅打包这一步需要）
- 编译：Dev-C++（任意版本）或 g++ / MSVC

## 快速开始

### 1. 打包

```bash
python exe2cpp.py myapp.exe -o launcher.cpp
```

### 2. 用 Dev-C++ 编译

1. 打开 Dev-C++ → `文件` → `打开` → 选择 `launcher.cpp`
2. 按 `F11`（编译并运行），或菜单 `运行` → `编译`
3. 编译产物 `launcher.exe` 就是可分发的程序：双击运行即等于运行原来的 `myapp.exe`

命令行参数会自动透传：`launcher.exe -silent file.txt` 会把 `-silent file.txt` 传给被打包的程序。

## 打包选项

| 选项 | 说明 |
| --- | --- |
| `-o, --output PATH` | 输出的 `.cpp` 文件路径，默认 `launcher.cpp` |
| `--name NAME` | 还原后的文件名，默认沿用原 EXE 文件名 |
| `--no-wait` | 启动被打包程序后不等待其退出（启动器立即返回） |
| `--keep-temp` | 退出后保留还原出的文件，不删除 |
| `--same-dir` | 还原到启动器自身所在目录，而不是系统临时目录 `%TEMP%` |
| `--args TEXT` | 传给被打包程序的固定附加参数 |

> 若附加参数以 `-` 开头（如 `-silent`），命令行里请用等号写法，避免被识别成选项：`--args="-silent"`。

示例：

```bash
# 还原到启动器旁边，附加静默参数，退出后保留文件
python exe2cpp.py myapp.exe -o launcher.cpp --same-dir --args="-silent" --keep-temp
```

## 示例程序

[`examples/hello.c`](examples/hello.c) 是一个最小演示：

1. 先用 Dev-C++ 把 `hello.c` 编译成 `hello.exe`
2. 运行：

```bash
python exe2cpp.py hello.exe -o hello_launcher.cpp
```

3. 在 Dev-C++ 中编译 `hello_launcher.cpp` 并运行，效果与直接运行 `hello.exe` 一致。

## 限制与说明

- **被打包程序类型**：支持原生 Windows 可执行文件（PE32 / PE32+）。.NET 程序、自解压包等也按原样释放运行。
- **同目录依赖**：如果原 EXE 依赖旁边的 DLL、配置文件或资源，仅打包单个 EXE 时这些文件不会被带上；把启动器放到原程序目录，或使用 `--same-dir` 可缓解该问题。
- **源码体积**：每字节在源码中约占 6 个字符（`0xXX, `）。1 MB 的 EXE 约生成 6 MB 的 `.cpp`。体积较大的程序建议在内存充足的机器上编译；超大程序请谨慎使用。
- **路径与权限**：默认释放到 `%TEMP%`；若目标机器临时目录被限制，可改用 `--same-dir`。
- **退出码**：默认等待子进程结束并透传其退出码；`--no-wait` 时退出码为 0。

## 目录结构

```
exe2cpp/
├── exe2cpp.py                  # 打包器（Python 3）
├── src/
│   └── launcher.template.cpp    # 启动器模板，打包器读取并填充
├── examples/
│   └── hello.c                  # 演示用被打包程序源码
├── README.md
└── LICENSE
```

## 免责声明

本工具仅用于打包、分发你有权处理的程序（例如你自己开发的软件、绿色便携工具等）。请勿用于复制、分发未经授权的版权软件，或绕过任何授权、许可与保护机制。因不当使用造成的后果由使用者自行承担。

## License

[MIT](LICENSE)
