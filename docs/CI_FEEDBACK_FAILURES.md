# CI 反馈通道的失败模式

这份文档记录的是**让 CI 报告说谎**的那一类缺陷。它们比编译错误危险得多：
编译错误会自己暴露，而错误的报告会把责任推给错误的方向。

本项目在 M0 阶段被这类问题反复耽误，每次都表现为"我以为知道了，其实不知道"。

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
