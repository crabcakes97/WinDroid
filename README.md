<p align="center">
  <img src="assets/icon.svg" alt="WinDroid" width="96" height="96">
</p>
<p align="center"><img src="assets/cronch-labs.svg" alt="WinDroid CRONCH Labs" width="800"></p>

# WinDroid — HarmonyOS NEXT 🪟
**Native HarmonyOS research port · CRONCHWEI QA 0.0.1**

An experimental native Huawei HarmonyOS port of CRONCH Labs WinDroid 0.8.2 CRONCH7, based on [WindySha's WinDroid](https://github.com/WindySha/WinDroid) and [Everett's PocketNT](https://github.com/everettjf/PocketNT). The target is the Nova 12 Ultra on HarmonyOS NEXT/7.

> **Source checkpoint only.** The native host bridge passes Linux host fixtures. Windows 10 Mobile has not booted on HarmonyOS, and no signed HAP is available yet. Android capability claims do not automatically transfer to HarmonyOS.

## What the native port contains

| Component | Status |
| --- | --- |
| Native POSIX-style session bridge for the original WinDroid protocol | Implemented; host fixtures passed |
| Shared frame descriptor, BGRA stride, damage handling, size and touch messages | Implemented; host fixtures passed |
| ArkTS / Node-API compatibility diagnostics | Source present; native SDK compilation pending |
| HarmonyOS window rendering, native launcher and lifecycle | Still needs integration |
| PocketNT's Windows ARM64 syscall/process/runtime compatibility | Device-specific research required |
| Audio, vibration, camera, guest image import and Windows shell | Not yet verified on HarmonyOS |

The original Android runtime maps Windows ARM64 code into Linux processes and intercepts NT system calls. HarmonyOS has its own compatibility and app sandbox rules; the runtime must be validated through supported native APIs rather than assuming Linux-specific facilities exist.

No Windows binary or image is bundled, and the port introduces no root or operating-system security modifications.

## Source, research and build

- [HarmonyOS port documentation](harmony/README.md)
- [Native C++ bridge](harmony/native/)
- [ArkTS / Node-API source](harmony/overlay/entry/src/main/)
- [Host test fixtures and results](harmony/tests/)
- [Official Huawei NDK guide](https://developer.huawei.com/consumer/en/doc/HarmonyOS-Guides/ndk-development-overview/)
- [Official DevEco CLI build guide](https://developer.huawei.com/consumer/en/doc/HarmonyOS-Guides/ide-command-line-building-app/)
- [Original WinDroid architecture](docs/architecture.md)

```sh
bash harmony/tests/run.sh
```

The host test checks the actual portable C++ protocol implementation using fixture frames and socket messages, not a Windows image. The HarmonyOS app requires the official matching SDK and device signing. Guest boot still requires a supported runtime architecture.

## Android edition

The CRONCH7 Android source and releases remain separate. See [Android CRONCH7](https://github.com/crabcakes97/WinDroid/tree/cronch-0.8.2-perf7-qa), [Android main](https://github.com/crabcakes97/WinDroid/tree/main), and [upstream WinDroid](https://github.com/WindySha/WinDroid) for the existing working Android project.

## 简体中文

本分支尝试将 CRONCH Labs WinDroid 0.8.2 移植到 HarmonyOS NEXT。已实现原有会话协议的 C++ 显示与触摸通信桥接，并通过 Linux 主机测试。尚未编译签名 HAP；HarmonyOS 实机 Windows 启动、图形显示、音频和其他硬件功能均未验证。Android 版本不受影响。

## Credits and licence

- [WindySha](https://github.com/WindySha): original WinDroid project.
- [Everett](https://github.com/everettjf/PocketNT): PocketNT kernel foundation.
- [CRONCH Labs / RomLord14495 (crabcakes97)](https://github.com/crabcakes97): CRONCH community fork and HarmonyOS QA research.

[GPL-3.0](LICENSE) · [Third-party notices](THIRD-PARTY.md) · [CRONCH Labs](https://github.com/crabcakes97/CRONCH-Labs)

Try [Lumia Keyboard Reborn — HarmonyOS NEXT](https://github.com/crabcakes97/LumiaKeyboardReborn/tree/cronch-harmonyos-qa).
