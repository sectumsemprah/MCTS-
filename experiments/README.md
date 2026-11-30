# 实验复现说明

已验证环境为 Windows 11、GNU C++ 14.2.0、CMake 3.24.0、Python 3.12.4 和 Matplotlib 3.8.4。构建类型为 Release。Windows 使用 PowerShell 从仓库根目录运行以下命令。脚本将源文件复制到全新的临时目录，避免 MinGW Makefiles 无法解析中文路径，运行 CTest、正式实验和绘图，并校验逻辑结果。

```powershell
./experiments/reproduce.ps1 -Reference results/formal
```

已有 Release 构建时，以下命令可分别执行试跑、正式采集与绘图。构建需要生成 `uct_experiment` 和 `uct_memory`。绘图依赖 Matplotlib 和 NumPy。

```text
python experiments/run.py build results/pilot --pilot
python experiments/run.py build results/formal
python experiments/plot.py results/formal results/figures
```

## 冻结的配置与绘图字段

参数以 `config.json` 为准。局面以 `data/positions.csv` 为准。试跑取每个阶段首个局面、50 次模拟、前两个种子，每个先后手两局。

| 文件 | 每行粒度 | 作图字段 |
|---|---|---|
| search.csv | 算法、预算、局面、种子 | optimal、nodes、unique_states、edges、lookups、hits |
| time.csv | 单步搜索组合、独立重复编号 | elapsed_ns |
| memory.csv | 单步搜索组合、独立重复编号 | peak_bytes |
| matches.csv | 算法、预算、先后手、种子 | player（1 为先手）、outcome（1 胜、0 平、−1 负） |

主分组为 `algorithm,budget`。局面阶段用 `phase` 分层，随机对局按 `player` 分层。对照同一预算下相同 `state_key,seed` 的记录。性能重复不增加决策样本数。正式数据存于 `results/formal`，试跑数据存于 `results/pilot`。校验脚本比较搜索、对局与本工具链下的内存记录，耗时允许波动。更换标准库后内存记录可能变化。
