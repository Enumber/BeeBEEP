[English](README.md) · **中文**

# BeeBEEP —— 微信风格改版

> ⚠️ **本项目是 BeeBEEP 的修改版，不是原版程序。**
> 原版：**BeeBEEP, Copyright (C) 2010-2021 Marco Mastroddi** ·
> fork 自 [Stkai/BeeBEEP](https://github.com/Stkai/BeeBEEP) ·
> 修改者 **ENum**（GitHub：[Enumber](https://github.com/Enumber)）·
> 许可证仍为 **GPL-3**（未更改）·
> 具体改了什么、什么时候改的见 [MODIFICATIONS.md](MODIFICATIONS.md)。

---

BeeBEEP 是一个**不需要服务器的局域网聊天工具**：在同一个局域网内（办公室、家里、网吧）
互相聊天和传文件，**不需要服务器、不需要账号、不需要联网**，消息经 AES 加密，也支持
在 VPN 上使用。

这个 fork 把界面改成了**微信风格**（面向中文用户），并修复了若干窗口行为问题：

- **搜索框三合一**：聊天、联系人、群组一个框搜完，删掉了底部那四个选项卡
- 菜单栏和工具栏全部折叠进右上角一个 **「+」** 按钮
- 窗口只有**窄（480px）/ 宽（960px）两档**，一个按钮切换
- 放大后再缩小，**准确回到原来的位置**（原来会跑偏，贴边的窗口再也回不来）
- **不会被拖出屏幕外**再也找不到
- 「+」菜单和托盘可在**不透明**与**透明（点击穿透）**之间切换——不是百分比透明度；透明时点击会穿到桌面，重启后记住
- 关闭窗口时**弹窗询问：最小化到托盘，还是退出？**，可勾选「记住我的选择」
- 过长的聊天标题不再被无声截断，改为省略号 + 悬浮显示完整名称
- 新增的中文文案都带英文回退，**非中文系统不会显示乱码**
- **「关于」对话框**里写明了这是修改版、谁改的、什么时候改的，并给出本仓库地址——
  拿到编译好的程序的人也能找到源代码

## 安装

下载发布包解压，在 `beebeep` 可执行文件旁边运行安装器：

```bash
bash install.sh
```

有图形界面时会弹出**安装窗口**（无显示器则回退终端问答），依次确认——安装位置（用户目录 / 自定义路径 / 系统级 `/opt`，
后者走 `sudo`）、要不要开机自启动、自启动时**隐藏到托盘**（`--hidden`）还是显示窗口、
要不要放桌面图标，以及**你在局域网里显示的昵称**（写入可执行文件旁边的 `beebeep.ini`，
便携模式）。一路回车就是默认值。

安装器也能直接在源码仓库里用：它会自动找到编译出来的 `test/beebeep` 和
`src/images/beebeep.png` 图标，不需要先 `make install`。

运行需要 Qt 5 运行库；缺了的话安装器会检测出来、打印下面这条命令并中止：

```bash
sudo apt install libqt5widgets5 libqt5network5 libqt5multimedia5
```

<details>
<summary>高级选项</summary>

```bash
bash install.sh --system            # 系统级安装（需要管理员）：装到 /opt + /usr/share
bash install.sh --prefix ~/apps     # 把程序复制到 ~/apps/beebeep 再建图标
bash install.sh --autostart         # 非交互地打开开机自启动（隐藏到托盘）
bash install.sh --no-desktop-icon   # 只进应用菜单，不放桌面图标
bash install.sh --uninstall         # 卸载图标、菜单项与自启动项
bash install.sh --help              # 查看用法
```

管道调用或带参数运行时不会有任何提问。`--uninstall`（有显示器时弹出确认窗） 只清理对应模式装的东西，所以卸载
系统级安装要写 `bash install.sh --system --uninstall`；`--uninstall` 与
`--prefix`/`--system` 同时给出时，复制过去的程序目录也会一并删除。
</details>

## 编译

需要 Qt 5 和 C++ 工具链（在 Qt 5.15.13 / Ubuntu 24.04 上测试通过）。Debian/Ubuntu 上先装依赖：

```bash
sudo apt install build-essential libgl1-mesa-dev libqt5x11extras5-dev \
     libxcb-screensaver0-dev qtmultimedia5-dev libqt5multimedia5-plugins \
     libavahi-compat-libdnssd-dev qtbase5-dev qtchooser qt5-qmake qtbase-dev-tools
```

然后推荐直接用仓库自带的脚本——它会先清掉上次的产物，并把并行任务数限制在
`nproc - 3`，避免编译时内存被吃光（`GuiMain.cpp` 这个文件很大）：

```bash
./compile.sh
```

或者手动执行：

```bash
qmake -o Makefile beebeep-desktop.pro
make -j$(nproc)
```

两种方式产物都在 `test/beebeep`，直接运行即可：

```bash
./test/beebeep
```

`./clean_all.sh` 可清理编译产物。`beebeep.pri` 里还定义了 `make install` 目标，支持
`PREFIX` / `BINDIR` / `DATADIR` / `PLUGINDIR`，会一并安装 `.desktop` 和 AppStream 元数据。

> `README-BUILD.txt` 和 `README-LINUX.txt` 是**上游遗留文档**，仅供参考。
> 其中 `README-BUILD.txt` 讲的是 Windows / MSVC / Qt 5.5 静态编译，**不是**本 fork 的编译方式，
> 请以上面的步骤为准。

## 自动升级

本改版查的是**自己的** GitHub Release，不是上游的。上游那套版本检查
（「设置 → 启动时 → 检查新版本」）在这里默认关着：它只会把你指向没改过的原版，
装上去等于把这个改版覆盖掉。

- **自动（默认开）。** 连上网络约 12 秒后到 GitHub 查本改版最新 Release。有新版 Linux 包且
  安装目录可写时，**后台下载，退出程序时替换二进制**（不再往默认聊天塞系统消息，也不发
  桌面通知）。可执行文件旁的 `beebeep.ini` 不在压缩包里，不会被覆盖。失败安静跳过。
- **关掉。** 「设置 → 启动时 → 启动时自动检查更新」（默认开）。安装时也会问一次，
  非交互可用 `bash install.sh --auto-update` / `--no-auto-update`。
- **手动。** 「信息 → 现在检查更新...」立刻查；目录可写则静默后台下载（不弹「要不要」），
  已暂存则静默，不可写则直接打开下载页；仅网络错误/已是最新时短提示。

若装在 `/opt/...` 这类需 root 的路径，就地替换需要写权限：用 `sudo` 跑 `install.sh`，
或自行解压 `linux-x86_64` 压缩包覆盖安装目录。

## 已知限制

- 新增的中文文案是运行时根据语言设置直接选取的，没有走 Qt 的 `.ts` 翻译文件，
  因此无法用 Qt Linguist 翻译；繁体中文（`tw`）用户看到的也是简体文案。
- `plugins/` 下的可选文字标记插件编译不过（上游原有问题，moc 报 "Undefined interface"），
  不影响主程序。

## 说实话

界面改版是我一边用一边改出来的，不一定符合所有人的审美，也可能还有没发现的问题。
欢迎提 Issue / PR 一起改 🙂

## 许可证

**GPL-3**，与原版 BeeBEEP 相同：许可证全文见 [`COPYING`](COPYING)，
原作者版权声明见 [`COPYRIGHT.txt`](COPYRIGHT.txt)。
因为 BeeBEEP 本身是 GPL-3（传染性许可证），本修改版也必须继续使用 GPL-3，
不能改成其它许可证，原作者的版权声明全部保留。
按 GPL-3 第 5(a) 条要求，「谁在什么时候改了什么」记录在
[`MODIFICATIONS.md`](MODIFICATIONS.md)。

---

<details>
<summary>原上游项目说明 / Original upstream description</summary>

Fork from https://sourceforge.net/projects/beebeep/ — BeeBEEP is a secure (encryption
based on Rijndael Algorithm, AES) peer to peer office messenger. You can talk and send
files with all your colleagues inside a local area network such of an office, home or
internet cafe without a server. BeeBEEP works also with VPNs. This serverless
application is indispensable in all those places where privacy and security an
essential requirement.

</details>
