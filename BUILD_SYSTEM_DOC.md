# G5 构建系统核心机制文档

## 📋 文档目的

本文档基于成功构建的 G501 项目，详细解析构建系统的核心机制，用于指导 m504 项目的诊断和修复。

---

## 🏗️ 构建系统架构

### 核心组件关系

```
┌─────────────────────────────────────────────────────────────┐
│                    FPS 文件系统                              │
│  ┌──────────────┐         ┌──────────────┐                 │
│  │   mxxx.fps   │         │    e1.fps    │                 │
│  │  模块定义     │         │  环境配置     │                 │
│  └──────┬───────┘         └──────┬───────┘                 │
│         │                        │                          │
│         │ 解析为环境变量          │                          │
│         │ m0sector, m0name...    │ e0compiler, e0standard...│
│         └──────────┬─────────────┘                          │
└───────────────────┼─────────────────────────────────────────┘
                    │
                    ▼
┌─────────────────────────────────────────────────────────────┐
│              构建脚本 (a0-a5.sh)                             │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  a0zone2clear.sh  - 清空 Zone 目录                  │   │
│  │  a1zone2mkdir.sh  - 创建 Zone 目录结构               │   │
│  │  a2func2clear.sh  - 清理单个模块产物                 │   │
│  │  a3func2build.sh  - 核心构建脚本 ⭐                  │   │
│  │  a4func2show.sh   - 生成依赖关系图                   │   │
│  │  a5func2hide.sh   - 清理依赖图文件                   │   │
│  └──────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
                    │
                    ▼
┌─────────────────────────────────────────────────────────────┐
│              构建产物目录结构                                │
│  M{zone}/  - 用户源码 (带 _ 前缀)                           │
│  F{zone}/  - 生成的源文件 (.hh/.cc)                        │
│  D{zone}/  - 动态库 (.so)                                  │
│  S{zone}/  - 静态库 (.a)                                   │
│  A{zone}/  - 可执行文件 / AppImage                          │
└─────────────────────────────────────────────────────────────┘
```

---

## 📝 FPS 文件格式详解

### 1. 模块定义文件 (`mxxx.fps`)

**格式：**
```
sector|name|type|tier|version|reliance|comment||m0||e1:"过滤条件"
```

**字段说明：**

| 字段 | 说明 | 示例 | 约束 |
|------|------|------|------|
| `sector` | Zone 编号 | `504` | 3位数字 |
| `name` | 模块名称 | `dbconn` | 小写字母+数字 |
| `type` | 模块类型 | `FCTN`/`ACTN`/`EXTN` | 必须大写 |
| `tier` | 语言层级 | `0` (C) / `0+` (C++) | `0` 或 `0+` |
| `version` | 版本号 | `v1` | 格式: `v{数字}` |
| `reliance` | 依赖列表 | `f504dbconn0v1.hh,libpq` | 逗号分隔，`-` 表示无依赖 |
| `comment` | 模块描述 | `database connection` | 任意文本 |
| `e1:"过滤条件"` | 环境过滤 | `e1:"comment == '76 github'"` | 可选，用于选择 e1.fps 中的配置行 |

**解析规则：**
- FPS 解析器会将每行解析为环境变量：
  - `m0sector`, `m0name`, `m0type`, `m0tier`, `m0version`, `m0reliance`, `m0comment`
- 如果 `e1:"过滤条件"` 存在，会从 `e1.fps` 中筛选匹配的行，解析为 `e0*` 变量

### 2. 环境配置文件 (`e1.fps`)

**格式：**
```
compiler|standard|warning|optimize|features|shared|static|icon|comment||e0||
```

**字段说明：**

| 字段 | 说明 | 示例 |
|------|------|------|
| `compiler` | C/C++ 编译器 | `gcc g++` 或 `clang clang++` |
| `standard` | 语言标准 | `-std=gnu17 -std=c++20` |
| `warning` | 警告选项 | `-Wall -Wextra ...` |
| `optimize` | 优化级别 | `-O3` |
| `features` | 特性标志 | `-ggdb -pthread -fPIC -fopenmp` |
| `shared` | 动态库链接 | `-rdynamic -shared -fPIC -lpq` |
| `static` | 静态库选项 | `rcs` |
| `icon` | 图标名称 | `exp1` |
| `comment` | 配置标识 | `76 github` |

**解析规则：**
- 解析为环境变量：`e0compiler`, `e0standard`, `e0warning`, `e0optimize`, `e0features`, `e0shared`, `e0static`, `e0icon`
- `compiler` 字段会被拆分为数组：`cplar[0]` (C编译器), `cplar[1]` (C++编译器)
- `standard` 字段会被拆分为数组：`stdar[0]` (C标准), `stdar[1]` (C++标准)

---

## 🔧 构建脚本核心机制

### a3func2build.sh 核心流程

#### 1. 依赖收集 (`collect_deps_`)

**功能：**
- 递归收集所有 G1 依赖（项目内函数库）
- 收集 LX 依赖（系统库）
- 拓扑排序确保构建顺序

**G1 依赖识别：**
- 正则表达式：`^[f][0-9]+[a-zA-Z]+[0-9]+[v][0-9]+[.][hHpPxX]+`
- 示例：`f504dbconn0v1.hh`
- 解析：`f` + `504` (sector) + `dbconn` (name) + `0` (tier) + `v1` (version) + `.hh` (ext)

**LX 依赖识别：**
- 不符合 G1 正则的依赖项
- 示例：`libpq`, `pthread`, `x11`

**拓扑排序：**
- 使用 DFS 检测循环依赖
- 输出 `sorted_g1_deps` 数组（按依赖顺序）

#### 2. 文件命名规则

**函数库 (FCTN)：**
- 文件名：`f{zone}{name}{tier}v{version}`
- 示例：`f504dbconn0v1`
- 头文件：`f504dbconn0v1.hh` (C++) 或 `f504dbconn0v1.h` (C)
- 源文件：`f504dbconn0v1.cc` (C++) 或 `f504dbconn0v1.c` (C)
- 动态库：`libf504dbconn0v1.so`
- 静态库：`libf504dbconn0v1.a`

**动作 (ACTN)：**
- 文件名：`a{zone}{name}{tier}v{version}`
- 示例：`a504dbdemo0v1`
- 可执行：`a504dbdemo0v1`

**导出 (EXTN)：**
- 文件名：`a{zone}{name}{tier}v{version}` (同 ACTN)
- AppImage：`A504DBDEMO` (大写)

#### 3. 构建类型处理

**FCTN (函数库)：**
1. 从 `M{zone}/_{fname}.{fhsty}` 读取用户源码
2. 生成 `F{zone}/{fname}.{fhsty}` (包含依赖头文件)
3. 生成 `F{zone}/{fname}.{fcsty}` (包含实现)
4. 编译为 `.o` 文件
5. 链接为 `D{zone}/lib{fname}.so`
6. 打包为 `S{zone}/lib{fname}.a`

**ACTN (可执行程序)：**
1. 收集所有 G1 依赖（拓扑排序）
2. 为每个依赖的 sector 添加 `-LD{sector}/` 和 `-Wl,-rpath=$ORIGIN/../D{sector}/`
3. 生成 `A{zone}/{fname}.{fhsty}` 和 `A{zone}/{fname}.{fcsty}`
4. 编译链接为 `A{zone}/{fname}`
5. 移动源文件到 `F{zone}/`

**EXTN (AppImage)：**
1. 先构建所有 G1 依赖（FCTN）
2. 复制依赖库到 `A{zone}/_{fname}/usr/lib/`
3. 设置 RPATH 使用 `$ORIGIN` 相对路径
4. 构建主程序（类似 ACTN）
5. 收集运行时依赖（ldd）
6. 创建 AppRun 脚本
7. 打包为 AppImage

---

## ⚠️ 常见问题诊断

### 问题 1: 依赖解析失败

**症状：**
```
FPS file m504.fps not found for dependency f504dbconn0v1.hh
```

**原因：**
- FPS 文件中依赖项格式错误
- sector 不匹配

**检查：**
1. 确认依赖项格式：`f{zone}{name}{tier}v{version}.{ext}`
2. 确认 `m{zone}.fps` 文件存在
3. 确认依赖项在 FPS 文件中存在对应条目

### 问题 2: 循环依赖

**症状：**
```
Dependency cycle detected.
```

**原因：**
- 模块间存在循环引用

**检查：**
- 使用 `a4func2show.sh` 生成依赖图
- 检查是否有 A→B→A 的循环

### 问题 3: 编译器配置错误

**症状：**
```
g++: error: unrecognized command line option '-std=c++20'
```

**原因：**
- `e1.fps` 中的标准版本与编译器不匹配
- 编译器版本过旧

**检查：**
1. 确认编译器版本：`g++ --version`
2. 检查 `e1.fps` 中的标准版本是否支持
3. 确认 `e1:"过滤条件"` 是否正确匹配到配置行

### 问题 4: 链接错误

**症状：**
```
undefined reference to `f504dbconn0v1::...`
```

**原因：**
- 依赖库未正确链接
- RPATH 设置错误

**检查：**
1. 确认依赖库已构建：`ls D504/libf504dbconn0v1.so`
2. 检查链接命令中是否包含 `-l{fname}` (去掉 `lib` 前缀和 `.so` 后缀)
3. 确认 RPATH 设置：`readelf -d D504/libf504dbconn0v1.so | grep RPATH`

### 问题 5: 头文件找不到

**症状：**
```
fatal error: f504dbconn0v1.hh: No such file or directory
```

**原因：**
- 头文件路径未正确添加到编译命令
- 依赖模块未构建

**检查：**
1. 确认头文件存在：`ls F504/f504dbconn0v1.hh`
2. 检查编译命令中是否包含 `-IF504/`
3. 确认依赖模块已构建

---

## 🔍 m504 项目诊断清单

### 1. FPS 文件检查

- [ ] `m504.fps` 格式正确
- [ ] 所有依赖项格式正确（G1: `f504xxx0v1.hh`, LX: `libpq`）
- [ ] tier 字段正确（C: `0`, C++: `0+`）
- [ ] 依赖关系无循环
- [ ] `e1:"过滤条件"` 正确（如果使用）

### 2. 环境配置检查

- [ ] `e1.fps` 中存在匹配的配置行
- [ ] 编译器路径正确
- [ ] 标准版本支持（C++20 需要 g++ 10+ 或 clang++ 10+）
- [ ] 系统库存在（如 `libpq`）

### 3. 目录结构检查

- [ ] `M504/` 目录存在，包含 `_f504*.hh` 和 `_f504*.cc` 文件
- [ ] `F504/`, `D504/`, `S504/`, `A504/` 目录可创建

### 4. 源码检查

- [ ] `M504/_f504*.hh` 文件存在且格式正确
- [ ] `M504/_f504*.cc` 文件存在且格式正确
- [ ] 头文件包含正确的依赖项
- [ ] 实现文件包含对应的头文件

### 5. 构建顺序检查

- [ ] Tier 0 模块先构建（无依赖）
- [ ] Tier 1 模块依赖 Tier 0
- [ ] Tier 2 模块依赖 Tier 1
- [ ] ACTN/EXTN 依赖所有需要的 FCTN

---

## 📊 项目对比 (m501 / m432 / m504)

| 项目 | m501 | m432 | m504 |
|------|------|------|------|
| Sector | 501 | 432 | 504 |
| 主要依赖 | 无外部库 | `Qt6Core, Qt6Gui, Qt6Pdf, Qt6Widgets` | `libpq` (PostgreSQL) |
| 模块数量 | 8 FCTN + 4 ACTN + 1 EXTN | 15 FCTN + 5 ACTN + 1 EXTN | 9 FCTN + 1 ACTN + 1 EXTN |
| 依赖复杂度 | 简单（项目内依赖） | 中等（项目内 + Qt6） | 中等（项目内 + 系统库） |
| 特殊处理 | 无 | Qt6 MOC 处理 | PostgreSQL 开发库 |
| e1 过滤条件 | `"comment == '76 github'"` | `"comment == '4x geom'"` | **缺失** ⚠️ |
| 构建状态 | ✅ 成功 | ✅ 成功 | ❌ 失败 |

### m504 潜在问题点

1. **FPS 第一行缺少过滤条件** ⚠️ **最关键**
   - 当前：`||e1`
   - 应为：`||e1:"comment == '100 product (gcc)'"` 或类似
   - **这是导致构建失败的主要原因**

2. **libpq 依赖：**
   - 需要确认系统已安装 PostgreSQL 开发库
   - 检查 `e1.fps` 中是否包含 `-lpq` 链接选项（已确认存在）
   - 确认头文件路径：`-I/usr/include/postgresql` 或类似

3. **依赖链较长：**
   - `dbmodel` 依赖 `timescale` → `dbcrud` → `dbconn`
   - 需要确保构建顺序正确（g432 有 15 个 FCTN，依赖链更长，已成功构建）

4. **版本一致性：**
   - 所有模块使用 `v1`，需要保持一致（g432 也全部使用 v1，已验证可行）

---

## 🛠️ 修复建议

### 步骤 1: 验证 FPS 文件

```bash
cd /opt/g5/m504

# 检查 FPS 格式
cat m504.fps | grep -v "^#" | grep -v "^$" | while IFS='|' read sector name type tier version reliance comment rest; do
  echo "检查: $sector|$name|$type|$tier|$version"
  # 验证格式
done
```

### 步骤 2: 验证环境配置

```bash
# 检查 e1.fps 中是否有匹配的配置
grep -E "comment.*76|comment.*github" e1.fps

# 检查编译器
g++ --version
clang++ --version

# 检查 PostgreSQL 库
pkg-config --libs libpq
pkg-config --cflags libpq
```

### 步骤 3: 逐步构建

```bash
# 1. 先构建 Tier 0 模块（无依赖）
# dbconn, dbcrud, timescale, dbmodel 的 tier 0

# 2. 再构建 Tier 1 模块
# dbconn, dbcrud, timescale 的 tier 1

# 3. 最后构建 Tier 2 和 ACTN/EXTN
```

### 步骤 4: 检查构建日志

- 查看 `a3func2build.sh` 的输出
- 确认依赖收集正确：`G1 deps on ...`
- 确认编译命令正确
- 确认链接命令包含所有依赖库

---

## 📚 参考资源

### 成功构建案例

1. **G501 项目** (`/opt/G501/`)
   - 简单依赖，无外部库
   - FPS: `e1:"comment == '76 github'"`
   - 8 个 FCTN + 4 个 ACTN + 1 个 EXTN

2. **G432 项目** (`/opt/g432/`) ⭐ **已验证**
   - Qt6 依赖，复杂依赖链
   - FPS: `e1:"comment == '4x geom'"`
   - 15 个 FCTN + 5 个 ACTN + 1 个 EXTN
   - 包含 Qt6 MOC 处理
   - **构建产物已验证存在**

### 参考文件

- 构建脚本：`/opt/g432/a3func2build.sh` (参考实现)
- FPS 示例：`/opt/g432/m432.fps` (复杂依赖示例)
- 环境配置：`/opt/g432/e1.fps` (Qt6 配置示例)

---

## ✅ 构建成功标准

1. 所有 FCTN 模块生成 `.so` 和 `.a` 文件
2. ACTN 模块生成可执行文件
3. EXTN 模块生成 AppImage
4. 无编译错误
5. 无链接错误
6. 依赖关系图可正常生成

---

## ✅ 文档验证（基于 G432 项目）

### 验证结果

**验证项目：** `/opt/g432/` (PDF Keypoint Viewer)
**验证日期：** 2024-12-19
**构建状态：** ✅ 成功构建

### 验证项

1. **FPS 文件格式** ✅
   - 第一行格式：`e1:"comment == '4x geom'"` ✓
   - 模块定义格式正确 ✓
   - 依赖关系格式正确 ✓

2. **e1.fps 配置** ✅
   - 存在匹配的配置行（comment: `4x geom`）✓
   - 包含 Qt6 相关配置（`-I/usr/include/qt6`）✓

3. **目录结构** ✅
   - `M432/` 包含所有源码文件（`_f432*.hh`, `_f432*.cc`）✓
   - `F432/` 包含生成的源文件 ✓
   - `D432/` 包含所有动态库（`libf432*.so`）✓
   - `A432/` 包含可执行文件和 AppImage ✓

4. **文件命名规则** ✅
   - FCTN: `f432xxx0v1` → `libf432xxx0v1.so` ✓
   - ACTN: `a432xxx0v1` (小写) ✓
   - EXTN: `A432XXX0V1` (全大写 AppImage) ✓

5. **依赖处理** ✅
   - 复杂依赖链（15 个 FCTN，多个 tier）✓
   - 外部库依赖（Qt6Core, Qt6Gui, Qt6Pdf, Qt6Widgets）✓
   - Qt6 MOC 处理（生成 `moc_*.cpp` 文件）✓

6. **构建产物** ✅
   - 所有 FCTN 生成 `.so` 文件 ✓
   - ACTN 生成可执行文件 ✓
   - EXTN 生成 AppImage（36MB）✓

### 关键发现

1. **FPS 第一行必须包含过滤条件**
   - g432: `e1:"comment == '4x geom'"` ✓
   - m504: `e1` ❌ (缺少过滤条件)

2. **复杂依赖链可以成功构建**
   - g432 有 15 个 FCTN，依赖链比 m504 更长
   - 证明依赖链长度不是问题

3. **外部库依赖处理正确**
   - g432 使用 Qt6，m504 使用 libpq
   - 两者都需要在 e1.fps 中正确配置

---

**最后更新：** 2024-12-19
**基于项目：** 
- G501 (成功构建案例 - 简单依赖)
- G432 (成功构建案例 - 复杂依赖，已验证) ⭐

