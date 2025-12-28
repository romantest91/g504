# m504 - PostgreSQL + TimescaleDB C++ CRUD Library

## 项目概述

m504 是一个基于 PostgreSQL 和 TimescaleDB 的 C++ CRUD 操作库，提供了类型安全、高性能的数据库操作接口。

## ⚠️ 重要约束

**核心构建组件（不可修改）：**
- `ENV/` - 环境配置目录
- `RSS/` - 资源文件目录
- `a0zone2clear.sh` - 区域清理脚本
- `a1zone2mkdir.sh` - 目录创建脚本
- `a2func2clear.sh` - 功能清理脚本
- `a3func2build.sh` - 构建脚本（核心）
- `a4func2show.sh` - 显示脚本
- `a5func2hide.sh` - 隐藏脚本
- `e1.fps` - 环境配置文件

**用户只需编辑：**
- `m504.fps` - 项目定义文件（定义模块依赖和版本）
- `M504/_fxxx*.{hh,cc}` - 功能模块源代码（FCTN类型）
- `M504/_axxx*.{hh,cc}` - 演示/动作程序源代码（ACTN/EXTN类型）

## 项目结构

```
m504/
├── m504.fps          # 项目定义文件（用户编辑）
├── e1.fps            # 环境配置（核心组件，不可修改）
├── a3func2build.sh   # 构建脚本（核心组件，不可修改）
├── M504/             # 源代码目录（用户编辑）
│   ├── _f504dbconn*.{hh,cc}    # 数据库连接管理
│   ├── _f504dbcrud*.{hh,cc}    # CRUD 操作
│   ├── _f504timescale*.{hh,cc} # TimescaleDB 功能
│   ├── _f504dbmodel*.{hh,cc}   # 数据模型
│   └── _a504dbdemo*.{hh,cc}    # 演示程序
├── F504/             # 功能库文件（构建系统自动生成）
├── A504/             # 可执行程序（构建系统自动生成）
├── D504/             # 动态库文件（构建系统自动生成）
├── S504/             # 静态库文件（构建系统自动生成）
├── ENV/              # 环境配置（核心组件，不可修改）
└── RSS/              # 资源文件（核心组件，不可修改）
```

## 构建系统工作原理

构建系统采用 **M → F/A/D/S** 的生成模式：

1. **M目录（源代码）**：包含以`_`开头的源代码文件
   - `_fxxx*.{hh,cc}` - 功能模块（FCTN）
   - `_axxx*.{hh,cc}` - 演示/动作程序（ACTN/EXTN）

2. **构建过程**：
   - 读取 `m504.fps` 项目定义文件
   - 从 `M504/` 目录读取源代码
   - 生成到 `F504/`（功能库，去掉`_`前缀）
   - 生成到 `A504/`（可执行程序）
   - 生成到 `D504/`（动态库）
   - 生成到 `S504/`（静态库）

3. **文件命名规则**：
   - M目录：`_f504dbconn0v1.hh` → F目录：`f504dbconn0v1.hh`
   - M目录：`_a504dbdemo0v1.hh` → A目录：`a504dbdemo0v1.hh`

## 功能特性

### 1. 数据库连接管理 (dbconn)
- `pg_conn_t`: PostgreSQL 连接包装类
- `conn_pool_t`: 连接池管理
- 自动重连、健康检查

### 2. CRUD 操作 (dbcrud)
- 类型安全的参数绑定
- INSERT/SELECT/UPDATE/DELETE 操作
- 批量操作支持
- 事务管理
- 预编译语句

### 3. TimescaleDB 功能 (timescale)
- 超表（Hypertable）创建和管理
- 块（Chunk）操作
- 数据压缩
- 连续聚合（Continuous Aggregates）
- 保留策略（Retention Policies）
- 数据分层（Data Tiering）

### 4. 数据模型 (dbmodel)
- 时序数据点（time_series_point_t）
- 指标数据（metric_t）
- 采样数据（sample_t）
- 时间范围查询
- 数据聚合

## 构建方法

### 标准构建流程

```bash
cd /opt/g5/m504
fps a3func2build.sh m504.fps
```

### 构建前准备

构建系统会自动执行以下步骤：
1. 清理旧文件（`a0zone2clear.sh`）
2. 创建必要目录（`a1zone2mkdir.sh`）
3. 清理功能文件（`a2func2clear.sh`）
4. 执行构建（`a3func2build.sh`）

### 构建后操作

- 查看构建结果：`fps a4func2show.sh m504.fps`
- 隐藏构建文件：`fps a5func2hide.sh m504.fps`

## 依赖要求

- PostgreSQL 开发库: `libpq-dev` 或 `postgresql-server-dev`
- TimescaleDB 扩展（需要在 PostgreSQL 中安装）
- C++20 编译器（clang++ 或 g++）

## 使用示例

```cpp
#include "f504dbconn1v1.hh"
#include "f504dbcrud1v1.hh"

using namespace db;

// 创建连接
conn_config_t config;
config.host = "localhost";
config.database = "mydb";
config.user = "postgres";

pg_conn_t conn(config);

// CRUD 操作
crud_ops_t crud(&conn);

// 插入数据
param_binder_t params;
params.add_string_("test");
params.add_int32_(100);
crud.insert_("mytable", {"name", "value"}, params);

// 查询数据
query_result_t result = crud.select_("mytable");
for (const auto& row : result) {
    std::cout << row.get_string_("name").value_or("") << std::endl;
}
```

## 演示程序

构建完成后，运行演示程序：

```bash
./A504/a504dbdemo0v1
```

演示程序将展示：
- 数据库连接
- CRUD 操作
- TimescaleDB 超表创建
- 事务处理
- 数据模型操作

## 设计特点

1. **类型安全**: 使用 C++20 variant 和 optional 确保类型安全
2. **RAII**: 自动资源管理，无需手动释放
3. **连接池**: 高效的连接复用机制
4. **参数化查询**: 防止 SQL 注入
5. **TimescaleDB 集成**: 完整的时序数据库功能支持

## 开发指南

### 添加新功能模块

1. 在 `m504.fps` 中添加模块定义：
   ```
   504|newfunc|FCTN|0+|v1|依赖模块|功能描述
   ```

2. 在 `M504/` 目录创建源代码文件：
   - `_f504newfunc0v1.hh` - 头文件
   - `_f504newfunc0v1.cc` - 实现文件

3. 运行构建：`fps a3func2build.sh m504.fps`

4. 生成的文件位于 `F504/` 目录（去掉`_`前缀）

### 添加演示程序

1. 在 `m504.fps` 中添加程序定义：
   ```
   504|newdemo|ACTN|0+|v1|依赖模块|演示程序描述
   ```

2. 在 `M504/` 目录创建源代码文件：
   - `_a504newdemo0v1.hh` - 头文件
   - `_a504newdemo0v1.cc` - 实现文件

3. 运行构建：`fps a3func2build.sh m504.fps`

4. 生成的可执行文件位于 `A504/` 目录

### 模块依赖管理

在 `m504.fps` 中使用 `reliance` 字段定义依赖关系：
- 直接依赖：`f504dbconn1v1.hh`
- 外部库：`libpq`
- 多个依赖用逗号分隔：`f504dbconn1v1.hh,f504dbcrud1v1.hh`

---

## 📚 相关文档

### 通用构建系统指南

- **`PROJECT_TEMPLATE_GUIDE.md`** ⭐ - **通用项目创建指南**
  - 适用于创建任何 `mxxx` 项目（不限于数据库功能）
  - 包含完整的项目创建步骤、模块添加方法、依赖管理
  - 提供多个项目模板示例

### 构建系统文档

- **`BUILD_SYSTEM_DOC.md`** - 构建系统核心机制详解
  - FPS 文件格式详解
  - 构建脚本工作原理
  - 常见问题诊断

- **`DIAGNOSIS_REPORT.md`** - 问题诊断指南
  - 构建失败排查步骤
  - 错误信息解读

### 其他文档

- **`DOWNLOAD_GUIDE.md`** - 项目打包下载指南
  - 如何打包项目
  - 下载到本地的方法

- **`MOC_EXPLANATION.md`** - MOC 处理说明（如适用）





