# G5 构建系统 - 项目创建指南

## 📋 文档目的

本文档提供通用的 G5 构建系统使用指南，适用于创建任何 `mxxx` 项目（如 m504、m501、m432 等），无论项目功能如何（数据库、GUI、算法等）。

---

## 🏗️ 项目结构

### 标准目录结构

```
m{zone}/
├── m{zone}.fps          # 项目定义文件（用户编辑）⭐
├── e1.fps               # 环境配置（核心组件，不可修改）
├── a0zone2clear.sh      # 区域清理脚本（核心组件）
├── a1zone2mkdir.sh      # 目录创建脚本（核心组件）
├── a2func2clear.sh      # 功能清理脚本（核心组件）
├── a3func2build.sh      # 构建脚本（核心组件）⭐
├── a4func2show.sh       # 显示脚本（核心组件）
├── a5func2hide.sh       # 隐藏脚本（核心组件）
├── M{zone}/             # 源代码目录（用户编辑）⭐
│   ├── _f{zone}xxx*.{hh,cc}    # 功能模块（FCTN）
│   └── _a{zone}xxx*.{hh,cc}    # 演示/动作程序（ACTN/EXTN）
├── F{zone}/             # 功能库文件（构建系统自动生成）
├── A{zone}/             # 可执行程序（构建系统自动生成）
├── D{zone}/             # 动态库文件（构建系统自动生成）
├── S{zone}/             # 静态库文件（构建系统自动生成）
├── ENV/                 # 环境配置（核心组件，不可修改）
└── RSS/                 # 资源文件（核心组件，不可修改）
```

**说明：**
- `{zone}` 为 3 位数字，如 `504`、`501`、`432`
- 用户只需编辑：`m{zone}.fps` 和 `M{zone}/` 目录下的源代码
- 其他目录和脚本为构建系统核心组件，**不可修改**

---

## 📝 核心文件说明

### 1. 项目定义文件 (`m{zone}.fps`)

**作用：** 定义项目的所有模块、依赖关系和构建配置

**格式：**
```
sector|name|type|tier|version|reliance|comment||m0||e1:"过滤条件"
```

**字段详解：**

| 字段 | 说明 | 示例 | 约束 |
|------|------|------|------|
| `sector` | Zone 编号 | `504` | 3位数字，必须与目录名 `m{zone}` 一致 |
| `name` | 模块名称 | `dbconn`, `parser`, `renderer` | 小写字母+数字，无空格 |
| `type` | 模块类型 | `FCTN`/`ACTN`/`EXTN` | 必须大写 |
| `tier` | 语言层级 | `0` (C) / `0+` (C++) | `0` 或 `0+` |
| `version` | 版本号 | `v1`, `v2` | 格式: `v{数字}` |
| `reliance` | 依赖列表 | `f504dbconn0v1.hh,libpq` | 逗号分隔，`-` 表示无依赖 |
| `comment` | 模块描述 | `database connection` | 任意文本，用于说明模块功能 |
| `e1:"过滤条件"` | 环境过滤 | `e1:"comment == '100 product gcc'"` | 可选，用于选择 e1.fps 中的配置行 |

**模块类型说明：**

- **FCTN (Function Library)**: 函数库，生成 `.so` 和 `.a` 文件
- **ACTN (Action)**: 可执行程序，生成可执行文件
- **EXTN (Exportation)**: 导出程序，生成 AppImage（自包含可执行文件）

**示例：**
```
# 第一行：项目配置（必须包含环境过滤条件）
sector|name|type|tier|version|reliance|comment||m0||e1:"comment == '100 product gcc'"

# 功能模块（FCTN）
504|dbconn|FCTN|0+|v1|-|database connection
504|parser|FCTN|0+|v1|f504dbconn0v1.hh|data parser
504|renderer|FCTN|0+|v1|f504parser0v1.hh|rendering engine

# 可执行程序（ACTN）
504|demo|ACTN|0+|v1|f504renderer0v1.hh|demo program

# AppImage（EXTN）
504|app|EXTN|0+|v1|f504renderer0v1.hh|standalone application
```

### 2. 环境配置文件 (`e1.fps`)

**作用：** 定义编译器和链接器配置（**核心组件，不可修改**）

**说明：**
- 包含多个编译环境配置（gcc、clang、不同优化级别等）
- 通过 `m{zone}.fps` 第一行的 `e1:"过滤条件"` 选择使用哪个配置
- 通常不需要修改，除非需要添加新的编译环境

**常见配置标识：**
- `100 product gcc` - GCC 生产环境
- `100 product (clang)` - Clang 生产环境
- `100 debug (clang)` - Clang 调试环境
- `76 github` - GitHub 构建环境
- `4x geom` - 几何项目配置

---

## 🔧 构建系统工作原理

### M → F/A/D/S 生成模式

构建系统采用统一的生成模式：

1. **M目录（源代码）**：包含以 `_` 开头的源代码文件
   - `_f{zone}xxx*.{hh,cc}` - 功能模块（FCTN）
   - `_a{zone}xxx*.{hh,cc}` - 演示/动作程序（ACTN/EXTN）

2. **构建过程**：
   ```
   读取 m{zone}.fps
   ↓
   解析模块定义和依赖关系
   ↓
   从 M{zone}/ 读取源代码（带 _ 前缀）
   ↓
   生成到 F{zone}/（功能库，去掉 _ 前缀）
   ↓
   编译链接生成：
   - D{zone}/libf{zone}xxx*.so  (动态库)
   - S{zone}/libf{zone}xxx*.a   (静态库)
   - A{zone}/a{zone}xxx*        (可执行文件)
   - A{zone}/A{ZONE}XXX*        (AppImage)
   ```

3. **文件命名规则**：
   - M目录：`_f504dbconn0v1.hh` → F目录：`f504dbconn0v1.hh`
   - M目录：`_a504demo0v1.hh` → A目录：`a504demo0v1.hh`
   - FCTN 生成：`libf504dbconn0v1.so` 和 `libf504dbconn0v1.a`
   - ACTN 生成：`a504demo0v1`（可执行文件）
   - EXTN 生成：`A504DEMO0V1`（AppImage，全大写）

---

## 🚀 创建新项目步骤

### 步骤 1: 创建项目目录

```bash
# 假设创建 m505 项目
mkdir -p /opt/g5/m505
cd /opt/g5/m505
```

### 步骤 2: 复制核心构建脚本

从现有项目（如 m504）复制核心组件：

```bash
# 复制构建脚本
cp /opt/g5/m504/a*.sh /opt/g5/m505/
cp /opt/g5/m504/e1.fps /opt/g5/m505/

# 复制核心目录（如果存在）
cp -r /opt/g5/m504/ENV /opt/g5/m505/ 2>/dev/null || true
cp -r /opt/g5/m504/RSS /opt/g5/m505/ 2>/dev/null || true
```

### 步骤 3: 创建项目定义文件

创建 `m505.fps`：

```bash
cat > m505.fps << 'EOF'
sector|name|type|tier|version|reliance|comment||m0||e1:"comment == '100 product gcc'"
505|base|FCTN|0+|v1|-|base utility library
505|core|FCTN|0+|v1|f505base0v1.hh|core functionality
505|demo|ACTN|0+|v1|f505core0v1.hh|demo program
EOF
```

**关键点：**
- 第一行必须包含 `e1:"过滤条件"`，用于选择编译环境
- `sector` 必须与目录名 `m505` 中的数字一致（`505`）
- 依赖关系使用 `f{zone}xxx0v1.hh` 格式（G1 依赖）或系统库名（LX 依赖）

### 步骤 4: 创建源代码目录

```bash
mkdir -p M505
```

### 步骤 5: 编写源代码

根据 `m505.fps` 中的定义，创建对应的源代码文件：

**功能模块（FCTN）示例：**

```bash
# 创建 base 模块
cat > M505/_f505base0v1.hh << 'EOF'
#ifndef F505BASE0V1_HH
#define F505BASE0V1_HH

namespace myns {
    class base_t {
    public:
        void hello();
    };
}

#endif
EOF

cat > M505/_f505base0v1.cc << 'EOF'
#include "f505base0v1.hh"
#include <iostream>

namespace myns {
    void base_t::hello() {
        std::cout << "Hello from base!" << std::endl;
    }
}
EOF
```

**可执行程序（ACTN）示例：**

```bash
cat > M505/_a505demo0v1.hh << 'EOF'
#ifndef A505DEMO0V1_HH
#define A505DEMO0V1_HH

#include "f505core0v1.hh"

int main(int argc, char* argv[]);

#endif
EOF

cat > M505/_a505demo0v1.cc << 'EOF'
#include "a505demo0v1.hh"

int main(int argc, char* argv[]) {
    // 使用功能模块
    return 0;
}
EOF
```

### 步骤 6: 构建项目

```bash
cd /opt/g5/m505
fps a3func2build.sh m505.fps
```

### 步骤 7: 验证构建结果

```bash
# 查看构建产物
ls -la F505/ D505/ S505/ A505/

# 运行可执行程序（如果创建了 ACTN）
./A505/a505demo0v1
```

---

## 📦 添加新模块

### 添加功能模块（FCTN）

1. **在 `m{zone}.fps` 中添加模块定义：**
   ```
   {zone}|newfunc|FCTN|0+|v1|依赖模块|功能描述
   ```

2. **在 `M{zone}/` 目录创建源代码文件：**
   - `_f{zone}newfunc0v1.hh` - 头文件
   - `_f{zone}newfunc0v1.cc` - 实现文件

3. **运行构建：**
   ```bash
   fps a3func2build.sh m{zone}.fps
   ```

4. **生成的文件：**
   - `F{zone}/f{zone}newfunc0v1.hh` - 生成的头文件（去掉 `_` 前缀）
   - `D{zone}/libf{zone}newfunc0v1.so` - 动态库
   - `S{zone}/libf{zone}newfunc0v1.a` - 静态库

### 添加可执行程序（ACTN）

1. **在 `m{zone}.fps` 中添加程序定义：**
   ```
   {zone}|newdemo|ACTN|0+|v1|依赖模块|演示程序描述
   ```

2. **在 `M{zone}/` 目录创建源代码文件：**
   - `_a{zone}newdemo0v1.hh` - 头文件（包含 `main` 函数声明）
   - `_a{zone}newdemo0v1.cc` - 实现文件（包含 `main` 函数实现）

3. **运行构建：**
   ```bash
   fps a3func2build.sh m{zone}.fps
   ```

4. **生成的可执行文件：**
   - `A{zone}/a{zone}newdemo0v1` - 可执行文件

### 添加 AppImage（EXTN）

1. **在 `m{zone}.fps` 中添加程序定义：**
   ```
   {zone}|newapp|EXTN|0+|v1|依赖模块|独立应用程序描述
   ```

2. **在 `M{zone}/` 目录创建源代码文件：**
   - `_a{zone}newapp0v1.hh` - 头文件
   - `_a{zone}newapp0v1.cc` - 实现文件

3. **运行构建：**
   ```bash
   fps a3func2build.sh m{zone}.fps
   ```

4. **生成的 AppImage：**
   - `A{zone}/A{ZONE}NEWAPP0V1` - AppImage（全大写，自包含可执行文件）

---

## 🔗 依赖管理

### 依赖类型

1. **G1 依赖（项目内依赖）：**
   - 格式：`f{zone}xxx0v1.hh`
   - 示例：`f504dbconn0v1.hh`, `f505base0v1.hh`
   - 构建系统会自动解析依赖关系，按拓扑顺序构建

2. **LX 依赖（系统库依赖）：**
   - 格式：系统库名（不含 `lib` 前缀和 `.so` 后缀）
   - 示例：`libpq` → `libpq`, `pthread` → `pthread`, `x11` → `x11`
   - 需要在 `e1.fps` 的 `shared` 字段中包含链接选项（如 `-lpq`）

### 依赖声明

在 `m{zone}.fps` 的 `reliance` 字段中声明：

```
# 单个依赖
504|parser|FCTN|0+|v1|f504dbconn0v1.hh|data parser

# 多个依赖（逗号分隔）
504|renderer|FCTN|0+|v1|f504parser0v1.hh,f504dbconn0v1.hh|rendering engine

# 项目内依赖 + 系统库
504|demo|ACTN|0+|v1|f504renderer0v1.hh,libpq|demo with database

# 无依赖
504|base|FCTN|0+|v1|-|base utility library
```

### 依赖顺序

构建系统会自动进行拓扑排序，确保：
- 被依赖的模块先构建
- 依赖其他模块的模块后构建
- 循环依赖会被检测并报错

---

## 🛠️ 构建命令

### 标准构建

```bash
cd /opt/g5/m{zone}
fps a3func2build.sh m{zone}.fps
```

### 构建前清理

构建系统会自动执行：
1. `a0zone2clear.sh` - 清空 Zone 目录
2. `a1zone2mkdir.sh` - 创建目录结构
3. `a2func2clear.sh` - 清理功能文件

### 构建后操作

```bash
# 查看构建结果和依赖关系
fps a4func2show.sh m{zone}.fps

# 隐藏依赖图文件
fps a5func2hide.sh m{zone}.fps
```

---

## 📋 项目模板示例

### 示例 1: 简单工具项目

```bash
# m506.fps
sector|name|type|tier|version|reliance|comment||m0||e1:"comment == '100 product gcc'"
506|utils|FCTN|0+|v1|-|utility functions
506|tool|ACTN|0+|v1|f506utils0v1.hh|command line tool
```

### 示例 2: 带外部库的项目

```bash
# m507.fps
sector|name|type|tier|version|reliance|comment||m0||e1:"comment == '100 product gcc'"
507|network|FCTN|0+|v1|libcurl|network operations
507|client|ACTN|0+|v1|f507network0v1.hh|network client
```

**注意：** 需要在 `e1.fps` 的对应配置行的 `shared` 字段中包含 `-lcurl`

### 示例 3: 多模块复杂项目

```bash
# m508.fps
sector|name|type|tier|version|reliance|comment||m0||e1:"comment == '100 product gcc'"
508|base|FCTN|0+|v1|-|base library
508|parser|FCTN|0+|v1|f508base0v1.hh|data parser
508|renderer|FCTN|0+|v1|f508parser0v1.hh|rendering
508|engine|FCTN|0+|v1|f508renderer0v1.hh,f508parser0v1.hh|main engine
508|demo|ACTN|0+|v1|f508engine0v1.hh|demo program
508|app|EXTN|0+|v1|f508engine0v1.hh|standalone app
```

---

## ⚠️ 常见问题

### 1. 构建失败：找不到环境配置

**错误：** `fps` 工具无法匹配 `e1:"过滤条件"`

**解决：**
- 检查 `m{zone}.fps` 第一行是否包含 `e1:"过滤条件"`
- 检查 `e1.fps` 中是否存在匹配的配置行（`comment` 字段）
- 注意：过滤条件中的字符串必须与 `e1.fps` 中的 `comment` 字段完全匹配

### 2. 链接错误：未定义的引用

**错误：** `undefined reference to 'xxx'`

**解决：**
- 检查 `m{zone}.fps` 中的依赖声明是否正确
- 检查系统库是否在 `e1.fps` 的 `shared` 字段中声明（如 `-lpq`）
- 确认依赖模块已成功构建

### 3. 头文件找不到

**错误：** `fatal error: f504xxx0v1.hh: No such file or directory`

**解决：**
- 确认依赖模块已构建（检查 `F{zone}/` 目录）
- 检查依赖声明格式是否正确：`f{zone}xxx0v1.hh`
- 确认 `sector` 编号一致

### 4. 循环依赖

**错误：** `Dependency cycle detected`

**解决：**
- 使用 `fps a4func2show.sh m{zone}.fps` 查看依赖关系图
- 重构代码，消除循环依赖
- 考虑将共同依赖提取到基础模块

---

## 📚 参考资源

### 成功案例

- **m501**: 简单项目，无外部库依赖
- **m432**: 复杂项目，Qt6 依赖，15 个 FCTN 模块
- **m504**: 中等复杂度，PostgreSQL 依赖，9 个 FCTN 模块

### 相关文档

- `BUILD_SYSTEM_DOC.md` - 构建系统核心机制详解
- `DIAGNOSIS_REPORT.md` - 问题诊断指南
- `DOWNLOAD_GUIDE.md` - 项目打包下载指南

---

## ✅ 检查清单

创建新项目时，请确认：

- [ ] 项目目录名格式正确：`m{zone}`（3位数字）
- [ ] `m{zone}.fps` 第一行包含 `e1:"过滤条件"`
- [ ] `m{zone}.fps` 中所有模块的 `sector` 字段与目录名一致
- [ ] `M{zone}/` 目录存在，包含所有源代码文件
- [ ] 源代码文件命名正确：`_f{zone}xxx0v1.{hh,cc}` 或 `_a{zone}xxx0v1.{hh,cc}`
- [ ] 依赖关系声明正确（G1: `f{zone}xxx0v1.hh`, LX: 系统库名）
- [ ] 外部库在 `e1.fps` 的 `shared` 字段中声明（如 `-lpq`）
- [ ] 构建脚本（`a*.sh`）和 `e1.fps` 已从现有项目复制

---

**最后更新：** 2024-12-27  
**适用版本：** G5 构建系统

