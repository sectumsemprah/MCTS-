## ADDED Requirements

### Requirement: 状态共享和路径回传

DAG-UCT SHALL 按完整状态键复用目标节点与出边，并按父节点和动作维护独立统计。每轮 MUST 只更新实际经过的边。

#### Scenario: 两条路径汇聚

两条置换路径 SHALL 指向同一节点。回传其中一条路径后，另一条路径的入边统计 MUST 保持原值。

#### Scenario: 关闭状态共享

关闭共享后，同局面、预算和种子 SHALL 产生与 Tree-UCT 相同的根统计。
