# 受击技能中的死亡表现

打开继承 ACT_GameplayAbility_HitReact 的 GA_HitReaction，进入 Class Defaults → Death。玩家和敌人可以使用不同子蓝图，每个角色只授予一个受击技能。保留普通 Hit React Montage。检查 Ability Triggers 中 Event.Hit.React 与 Event.Death 各有一条 Gameplay Event，旧蓝图若有覆盖请核对。State.Dead 不能列入本技能的 Activation Blocked Tags。

1. Death Montage 使用兼容骨架、非循环、全身 Slot 的倒地动作。AnimGraph 必须输出对应 Slot。Death Play Rate 默认 1。Hold Death Pose 默认开启，只调整本次播放实例。关闭后动作会混出，需要在 AnimBP 提供死亡待机姿态。
2. Death Effect 可选择一次性 Niagara System。Death Effect Socket 如 spine_03，未指定或找不到则用角色原点。Offset 在该坐标系中以厘米表示。Death Sound 可选。On Death Started 可扩展镜头与其他蓝图反馈。
3. 默认忽略尸体与 Pawn 的碰撞。未指定动画或播放失败时，Ragdoll If Missing Montage 会尝试使用骨骼网格的 Physics Asset。没有有效物理身体时请配置死亡动画。
4. 关闭 DamageComponent 的 Infinite Health 后测试。普通攻击、连续硬直中致命一击、格挡减伤后致死均应只触发一次死亡。死亡后不可再锁定，不应恢复移动、普通待机或缓存攻击。开启无限生命时应停在 1 HP 并继续普通受击。
5. 当前为单机表现。死亡表现由伤害组件的 Event.Death 触发，直接改写 Health 不经过此路径。此功能不包含资源文件、自动清尸、复活或联网同步。
