# 动作衔接与预输入

两个组件随 ACT_CharacterBase 创建。玩家输入来自 PlayerController，AI 仍可直接请求技能。技能激活条件、消耗和武器检查继续生效。

## 先测试原动画

- 角色蓝图选中 CombatInput，调整 Attack Buffer Seconds（0.18）和 Dodge Buffer Seconds（0.15）。时间按游戏秒计算。
- 轻攻击按下触发一次。连招输入窗口接受后由 ComboComponent 按原有规则处理。闪避恢复前点按轻攻击可在恢复时出招。
- 攻击期间点按闪避后松开，若 0.15 秒内开放取消则闪避一次。持续按住可等到首次可用窗口。闪避方向使用执行时的移动输入。
- 未送入连招的轻攻击和闪避共用一个待执行位置，后按覆盖先按。攻击恢复时先检查待执行闪避，再检查已提交的连招，然后恢复按住的防御，最后处理移动。松开防御取消恢复请求。
- 保留 Event.Combo.Window.Open、Event.Combo.Transition、Event.Combo.Window.Close 和 Event.Dodge.Recovery。

## 可选的独立窗口

在攻击或闪避 Montage 中用 ACT_AnimNotify_GPEvent 发送单点事件。每个攻击 Section 和每次闪避独立计时。未配置的通道使用原恢复事件。首次收到某通道的 Open 或 Close 后，该通道不再跟随本段的原恢复事件。

| 目标 | 开启 | 关闭 |
| --- | --- | --- |
| 闪避（攻击期间） | Event.Cancel.Dodge.Open | Event.Cancel.Dodge.Close |
| 防御 | Event.Cancel.Defend.Open | Event.Cancel.Defend.Close |
| 攻击 | Event.Cancel.Attack.Open | Event.Cancel.Attack.Close |
| 移动 | Event.Cancel.Move.Open | Event.Cancel.Move.Close |

- 提前开放闪避时，在攻击判定结束后、原 Transition 前放 Dodge.Open。需要持续到动作结束时可省略 Close。
- 延后开放防御时，在原恢复事件前先放 Defend.Close，在允许举防的位置放 Defend.Open。若移动已经取消当前动作，后续窗口也随之结束。
- 攻击接攻击仍需合法连招节点和输入窗口。闪避不能在自身窗口内取消为另一次闪避。无敌帧仍使用独立事件。
- 验收时检查提前短按、过期、长按只执行一次、松防、切换角色、连续 Section、AI 攻击及受击中断。避免跨 Section 的通知状态把旧关闭事件发给新动作。
