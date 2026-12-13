# CI 反馈通道的失败模式

这份文档记录的是**让 CI 报告说谎**的那一类缺陷。它们比编译错误危险得多：
编译错误会自己暴露，而错误的报告会把责任推给错误的方向。

本项目在 M0 阶段被这类问题反复耽误，每次都表现为"我以为知道了，其实不知道"。

## 第 0 条（最重要）：观测点在故障点下游

**这是本项目的核心教训，其余六条都是它的特例。**

一次真实的、代价最高的故障：

```
tools/check_workflows.py:6
    import yaml
ModuleNotFoundError: No module named 'yaml'
```

因果链：
1. `check_workflows.py` 依赖 PyYAML，`actions/setup-python` 不安装它
2. `static-checks` job 在 5 个 step 中的第 4 个失败（耗时 5 秒）
3. `build-and-test` 的 `needs: [static-checks]` 不满足 → **3 腿 matrix 从未启动**
4. 从未编译 → 从未上传 artifact → publish 下载到 0 个
5. 于是**所有诊断都正确地报告"什么也没发生"**

我们为此造了：liveness 记录、download-tree、`attempted` 标志、错误预算、
根因分组、元检查框架。**它们全部正确，全部无用。**

因为**它们全部从失败点之后开始观测**。一个从未启动的 job，
不会发布任何关于它为什么没启动的信息 —— 这不是工具的缺陷，是信息的不存在。

**唯一能看见它的是 `gh run view`**，因为它报告的是 **job**，
而"是否启动"正是 job 层面才能回答的问题。

### 规则

**当报告说"什么也没发生"时，第一个问题不是"报告为什么说谎"，
而是"报告者是否在故障点的下游"。**

### 结构性的修法（比流程更重要）

第 0 条的根因不是"忘了装 PyYAML"，而是**一个检查器可以阻塞编译**：

```yaml
build-and-test:
  needs: [static-checks]      # 检查器失败 → 全部编译停止
```

这条依赖把一个 lint 缺陷变成了"什么都看不见"。修法不是更小心地装依赖，而是去掉依赖：

- `build-and-test` 不再 `needs: [static-checks]`，**编译永远执行**；
- 静态检查 `continue-on-error`，且**每个检查器独立报告**，
  一个坏掉不会掩盖其余的，末尾打印 `static checks failed: N of 6`；
- 检查器因 `ModuleNotFoundError` 而死时，输出
  `::warning::<name> could not run: missing Python dependency`，
  明确这是**环境**问题而不是代码问题 —— traceback 说的是"检查器坏了"，
  那句话说的是"这个环境缺东西"，两者把人引向完全不同的地方。

由 `tools/test_missing_deps.py` 固定：用真实的 `__init__.py` 遮蔽模块，
断言退出码非零、消息可读、**无 traceback**、且给出修复命令；
同时断言两个 workflow 的编译 job 都不被静态检查门禁。

> **规则：检查器绝不允许阻塞编译。**
> 一个检查器的 bug 和一个编译器的 bug 是两个不同的事实，
> 折叠成一个，就意味着你无法分辨自己正在看哪一个。

先问"job 启动了吗"，再问"job 做了什么"。这是两个不同层次的问题，
需要两种不同的工具：

| 问题 | 工具 |
|---|---|
| job 启动了吗？ | `gh run view`（job 列表 + 时长） |
| job 做了什么？ | 孤儿分支上的 report.md |

**时长是最便宜的信号。** pc 运行从 25 秒变成 1 分 21 秒，
这个变化本身就说明它从"静态检查就死了"变成"真的在编译"。

## 已发生的六种模式

### 1. `cp <glob> <file>` 静默吞掉内容

```bash
cp -f "$d"/*.log artifacts/pico/build.log   # 3 个源文件 → 0 字节
```

`cp` 的多个源文件 + 单文件目标是错误，但被 `|| true` 吞掉，留下预先创建的空文件。
**症状：** 日志 0 字节，看起来像"没产生输出"。
**对策：** 用 `for f in ...; do cat "$f" >> dest; done` 拼接。
**回归测试：** `tools/test_flatten_artifacts.py` 里有"3 个日志变 0 字节"的对照用例。

### 2. `tee` 写到 workspace 而非产物路径

```bash
cmake --build . 2>&1 | tee pc-build.log      # 写到仓库根
```
产物收集步骤 `cp out/pc/*.log` 自然找不到它。
**症状：** 发布路径永远为空，但本地产物看起来正常。
**对策：** 从一开始就 `tee -a out/pc/build.log`，不要事后 `cp`。

### 3. 派生文件被多个生产者共同"拥有"

`report.md` 同时被 pc 和 pico 的 publish 声明为 owned path。pico 后推送时，用
只含 pico 的树重新生成了报告，把 pc 的存在从报告里抹掉了。
**症状：** 分支上的文件还在，但报告说 `missing`。**报告说谎，数据没丢。**
**对策：** 派生文件不属于任何生产者。先合并，再从合并后的树重新生成。

### 4. 缺少来源标注（SHA）

报告不说明它描述的是哪个提交，于是旧报告被当成当前状态。
**症状：** 把陈旧日志当新结果，误判 worker、误判代码状态。
**对策：** 报告头部必须写"由哪个 commit 生成"与"产物来自哪个 commit"，不一致时醒目警告。

### 5. `cancel-in-progress: true` 杀掉 publish

一轮 CI 约 4 分钟，推送间隔约 1 分钟，于是几乎每轮都在走到 publish 前被取消。
**关键认知：** 被取消的 run **无法**被 `always()` 救回。`always()` 只能在
活着的 run 内救"失败或跳过"的 job，不能复活整个被杀的 run。
**对策：** `cancel-in-progress: false`。诊断信息必须比下一次提交活得久。

### 6. 预设文件 schema 不合规，导致零编译

```json
"testPresets": [{ "name": "linux-gcc-explicit",
                  "binaryDir": "...",        // configure 专有字段
                  "cacheVariables": { ... } }]
```

CMake 拒绝解析**整个** `CMakePresets.json`：
```
CMake Error: Could not read presets ... Invalid extra field "binaryDir" in Preset
```
**症状：** 每轮 CI 在第一步就死，从未编译一行源码，因此没有任何源码错误可看，
表现为"没有二进制产物"。
**代价：** 这是最贵的一次 —— 它让前面五轮关于 `needs`/权限/并发的诊断全部
指向错误方向，因为那些诊断都建立在"构建确实跑了"的假设上。
**对策：** `tools/check_presets.py` 按 CMake 真实 schema 逐段校验字段白名单。

## 共同教训

**检查器对着坏输入亮绿灯，比没有检查器更危险。**

本项目中发生过两次：
- `check_workflows.py` 通过，但 `float-determinism-guard` 的 job key 曾被误删，
  其 steps 静默并入前一个 job —— YAML 依然合法。
- 所有本地检查通过，但 `CMakePresets.json` 字段错位使 CMake 拒绝读整个文件。

两次的共同点：**检查器验证了结构，没验证 schema 合规性**。
所以每新增一个检查器，都要问："如果输入是坏的但结构合法，它会放行吗？"

## 规则

1. **报告必须自证时效性** —— 带上它描述的 commit，并检测陈旧。
2. **派生文件不属于任何单一生产者** —— 从合并后的状态重新生成。
3. **诊断不能被下一次提交取消** —— `cancel-in-progress: false`。
4. **日志在失败前就要写入** —— `tee` 到最终路径，不依赖事后的 `cp`。
5. **每个检查器配一个"坏输入应当失败"的用例** —— 否则无法区分
   "检查通过" 与 "检查什么也没做"。
6. **区分"数据丢失"与"报告说谎"** —— 后者更常见，也更误导。

## 规则 7：声称"保守"的检查器，必须有一个"不得合并"的用例

这是本板上最重要的一条，因为它同时覆盖了两种完全相反的失效方向。

**实例 A（漏报）**：`-ffast-math` 的检测正则要求 flag 后必须跟空白，
所以 `target_compile_options(spd_core PRIVATE -ffast-math)` —— 最自然的写法 ——
是**不可见的**。检查器对着脏构建报告"干净"。失效方向是"漏"。

**实例 B（误合）**：根因分组的归一化把十进制数字剥掉了，于是
`unique problem number 0` … `number 9` 被合并成**一个**影响 10 个文件的根因。
这等于宣称九个真实问题已解决。失效方向是"误"。

两者是同一形状：**实现没有兑现它声称的原则，而一次通过的运行什么也证明不了。**

实例 B 尤其值得记住，因为原则是对的、实现违反了原则、而且**无法靠思考发现** ——
只有写出"它不该触发"的那个用例才暴露出来：

```
PASS  false-merge: distinct numbers do NOT collapse into one cause
```

所以规则是：

> **一个检查器声称自己保守，就必须有一个用例断言它不会误合（或漏报）。
> 只测"该触发的触发"，不测"不该触发的不触发"，等于没测。**

推论，同样重要：**测试装置本身也要被证明有效。**
一次改动如果没有真正应用到被测文件（行尾差异、模式不匹配、注释改写），
检查器会对着未修改的输入正确通过，于是报告"未检出" —— 冤枉了一个好检查器。
`test_harness_noop.py` 就是为此存在的：它注入一个故意的空操作改动，
并断言装置报告 `SKIP (harness: ...)` 而不是 `NOT DETECTED`。

**失败的用例和被误解的字段一样危险。**
`status.json` 的 `files` 字段曾被读作"发布了什么"，但它实际只列出"识别出的构建产物"。
一个字段回答的不是被问的问题，于是六个假设建立在它上面。
字段名要写清它回答的问题：`all_published_files` 与 `payload_files` 分开。
