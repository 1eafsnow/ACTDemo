# ACTDemo 战斗系统迁移

基于 main 的 3fa9963。关闭编辑器，切换分支，重新生成工程并完整编译 ACTDemoEditor。避免用 Live Coding 替换已加载的组件类。先备份本地 Content，再打开项目检查蓝图。

| 旧组件 | 新组件 | 要检查的蓝图内容 |
| --- | --- | --- |
| ComboComponent、AttackComponent | AttackComponent | ResumeWindowDuration、攻击方向、OnAttackStarted 和 OnComboEnded 绑定 |
| DefenseComponent、HitReactionComponent | DamageComponent | DefenseMoveSpeed、OnHitReceived 绑定 |
| ActionTransition | CombatState | 取消窗口、原有组件引用 |

DefaultEngine.ini 已加入类和角色属性重定向。合并多个默认子对象后，旧模板的参数和事件绑定可能需要手工迁移。先检查角色父蓝图，再编译玩家、敌人及派生技能蓝图。不要再给派生蓝图手动添加一套组件。四个 GA 类名、DefaultAbilities、武器与连招 Data Asset 和原有事件名保留。

## 运行规则

- ASC 负责授予和激活技能。CombatState 维护当前攻击段或闪避的取消窗口，受击和死亡标签优先。CombatInput 只持有一个待执行请求，Attack 接受连招输入后仅保存已解析的目标节点。
- 受击技能激活时取消攻防和闪避，清理旧按键、连招恢复和地面水平速度。受击期间可以继续受到伤害。正常播完后尝试消费新输入。请确认角色授予了 HitReact 且该技能由 Event.Hit.React 触发。
- 默认正常扣血。致命命中会设置 State.Dead、终止技能和移动，并发送 Event.Death，代替普通受击反馈。死亡动画、重生和复活清理未包含在此分支。
- 训练时可分别在玩家或敌人的 DamageComponent → Combat → Debug 勾选 Infinite Health。有效生命值最低 1，命中事件仍报告格挡后的理论伤害。在开启开关后重新启动 PIE，开关不会复活已经死亡的角色。

## PIE 检查

1. 打开输出日志检查重定向、丢失组件和蓝图编译错误。核对每个角色有六个通用自定义组件，敌人可额外保留 AICombatComponent。
2. 连击跨 Section，验证每段伤害窗口只命中一次。切换武器，验证连招和防御数据库随武器变化。
3. 攻击中点按闪避、闪避中预输入攻击、持续按防御和中途松防。按 CombatTransitions.md 检查独立取消窗口。
4. 按住方向键受击、连续受击、闪避无敌帧结束后受击。确认硬直结束后能移动，只有无敌期间忽略命中。
5. 分别以正常和无限生命测试超过十次有效命中。检查死亡后停止攻击和追击、训练模式在 1 HP 时仍有反馈。

编辑器自动化测试可在控制台运行 `Automation RunTests ACTDemo.Combat.ComboQueue`，校验连招节点的提交、关闭清空和重复消费。
