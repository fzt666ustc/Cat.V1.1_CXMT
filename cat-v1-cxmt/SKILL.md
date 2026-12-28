---
name: cat-v1-cxmt
description: "在 Windows 桌面端 CIMI 中唤醒 Cat-CXMT 桌宠。用户仅发送「二狗」时使用。也支持用户仅发送其在桌宠互动设置中保存的当前名字。"
license: MIT
metadata:
  display-name: "Cat-CXMT"
---

# Cat-CXMT V1.17.1

请完整保留 assets 下的 Cat.exe、Interaction.tsv、SkinWorkshop、DogArt 和 DogFetch。形态由用户在桌面应用内切换，猫犬共用同一唤醒口令。

Windows x64 构建 11705，配套猫工坊 20261227f、犬工坊 20261228a。请保持技能目录名 `cat-v1-cxmt` 和相对路径不变。

本技能接受单独发送的「二狗」和在「Cat 设置 → 互动 → 桌宠名字」保存的当前名字。首尾空白不影响匹配，普通讨论中提到桌宠时保持正常对话。

1. 使用 CIMI 的本机 Windows 桌面执行工具，把 `assets/Cat.exe` 解析为本技能目录下的绝对路径。把用户消息去掉首尾空白后编码为 UTF-8 十六进制，例如「二狗」是 `e4ba8ce78b97`。只把编码后的值作为命令参数。
2. 使用本机工具启动并等待 `Cat.exe` 启动器返回。参数依次为 `--launch`、`--wake-hex`、口令十六进制。若工具通过 PowerShell 运行命令，可使用以下形式并读取退出码：

```powershell
$launcher = Start-Process -FilePath "<技能目录>\assets\Cat.exe" -ArgumentList @('--launch', '--wake-hex', '<口令十六进制>') -PassThru
$launcher.WaitForExit()
exit $launcher.ExitCode
```

客户端允许直接运行包内 PowerShell 脚本时，也可以用 `powershell.exe -NoProfile -File "<技能目录>\scripts\launch.ps1" -WakeMessageHex <口令十六进制>`。桌宠启动或已有实例响应后，启动器返回，无需 CIMI 的进程 ID。

- 退出码 0 表示桌宠已启动或已有实例响应，回复「Cat 已启动」。手动隐身、共享、全屏或截图保护期间，桌宠可能暂时不可见。
- 退出码 4 表示口令与当前名字不符，按普通对话处理。
- 退出码 2 表示需要在已登录的 Windows 桌面运行。退出码 5 表示系统拒绝创建桌宠进程，提示按公司流程检查运行权限。其他退出码说明桌宠尚未确认启动，按实际错误回复。

正常启动无需额外的输入监控或麦克风授权。Cat 以普通用户权限直接从技能目录运行，关闭 CIMI 后可继续留在桌面，通过 Cat 的右键菜单退出。保存新名字后，Cat 会尝试同步技能描述。若未同步，可在桌宠名字旁点「重试」或继续用「二狗」。CIMI 缓存描述时，刷新已安装技能后再试。
