## ADDED Requirements

### Requirement: 精简源码并保留实验行为

重构 SHALL 保留棋盘规则、Minimax、Tree-UCT、DAG-UCT、固定局面生成、单步演示、对局、性能采集和绘图。命令行入口及产出格式 MUST 保持兼容。

#### Scenario: 固定输入复现

- **GIVEN** 仓库中的配置、种子和固定局面
- **WHEN** 从干净目录构建并完成正式实验
- **THEN** 固定局面、根统计、搜索、对局和峰值分配记录 SHALL 与基准一致
- **AND** 耗时按实测输出，两个图表 SHALL 可重新生成
