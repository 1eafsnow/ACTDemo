# 防御移动接入（UE 5.8）

1. 为每种武器建立独立的 Pose Search Database，例如 PSD_Sword_Defense。复用普通移动的 Schema、骨架、轨迹和 Pose History 配置。清除普通动作，加入持防待机、前后左右移动、起停及转向动作。检查索引构建结果。
2. 在对应 ACT_WeaponData 中启用 Can Defend，指定 Defense Database。进入、退出 Montage 可留空。检查角色已授予防御能力并绑定防御输入。
3. 打开实际装备后使用的 AnimBP，确认继承 ACT_AnimInstanceBase。在地面移动的 Motion Matching 节点上绑定 On Update，使用线程安全函数，将入口的 Node 引脚直接传给 Update Defense Locomotion。保留节点默认普通移动数据库。
4. 若已有 Chooser，在同一个 On Update 中先调用上述函数。返回 true 时跳过普通数据库选择，false 时执行原有选择并重新应用普通数据库列表（不能仅依赖上次选择的缓存）。两条路径都保留公共轨迹更新。不要在后续节点再次覆盖防御数据库。
5. 保留原有 Pose History 和 Montage Slot。格挡反馈需要叠加时使用独立 Slot 组和上半身分层混合。

## PIE 验收

- 调试实际角色实例，按住防御时检查 Use Defense Locomotion 和函数返回值为 true。查看 Motion Matching 当前动画来源，待机和四向移动都应来自防御库。
- 松开防御，即使退出 Montage 尚未结束，也应恢复普通搜索。测试闪避打断、从攻击后摇进入防御、卸武器、切换不同武器及离地。
- 清空 Defense Database 后应继续普通移动，保留原格挡判定。空数据库资产与未赋值不同，必须确保已配置有效动画。
