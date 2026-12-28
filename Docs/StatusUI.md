# 角色状态 UI

关闭编辑器并完整构建 ACTDemoEditor。默认使用原生 UMG 布局，角色和控制器需继承 ACT_EnemyCharacter 与 ACT_PlayerController。不要再在关卡蓝图中手动创建第二份 HUD。

- 本地玩家生命条和体力条在屏幕底部居中。体力与上限初始值均为 100。此版本只显示 GAS 实际属性，未引入技能消耗或体力恢复规则。
- 敌人 StatusWidgetComponent 使用屏幕空间，默认相对角色根组件 Z 为 120 cm，尺寸 180 × 24。可在敌人蓝图调整高度。默认在 2500 cm 内显示，Status Max Distance 设为 0 取消距离限制。Hide Full Health 可隐藏满血敌人。锁定时忽略距离和满血限制，死亡时隐藏。按单机玩家 0 判断距离与锁定，未做墙体遮挡检测。
- 安装自定义布局时，WBP_PlayerStatus 继承 ACT_PlayerStatusWidget，在玩家控制器的 Player Status Widget Class 选择它。WBP_EnemyStatus 继承 ACT_EnemyStatusWidget，在敌人 StatusWidgetComponent 的 Widget Class 选择它。可实现 On Targeted Changed 事件。
- 自定义布局中使用 ProgressBar，生命条 HealthBar、HealthDelayBar，玩家额外使用 StaminaBar、StaminaDelayBar。延迟条可省略。即时条背景需要透明，延迟条放在即时条后面。不要额外绑定 Percent。添加根控件后原生布局会让位给蓝图。
- Delay Seconds 是掉血后停留时间，Drain Seconds 是延迟条追赶时间。默认分别为 0.2 和 0.3 秒。

## PIE 检查

1. 检查玩家出生、切换 Pawn、重新控制后只有一套状态条。分别对两名敌人造成伤害，确认血条独立。
2. 用测试 GameplayEffect 修改 Stamina 和 MaxStamina，检查百分比与上限。连续扣血时只重启生命条的延迟，恢复时立即跟随。
3. 检查锁定、移出距离、死亡和销毁敌人。启用 Infinite Health 时生命最低为 1，血条不会按死亡处理。
