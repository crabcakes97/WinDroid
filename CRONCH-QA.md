# WinDroid CRONCH display QA — 0.8.0-cronch1

GPL-3.0 fork of [WindySha/WinDroid](https://github.com/WindySha/WinDroid), itself based on PocketNT. The existing upstream license, credits, and source history remain. No proprietary Windows image is included or downloaded by the build. The runtime is pinned to upstream image release v0.7.6, matching the official 0.8.0 update manifest. Use a legally obtained compatible image, as described in the upstream documentation.

- Android host orientation follows the system setting (portrait or landscape). Existing Windows session and guest dimensions stay intact: guest mode is fixed at startup. A landscape host can therefore display an upright guest with pillarboxing; this does **not** claim Windows shell landscape reflow or live guest rotation.
- Status and navigation bars remain visible. The display is fitted uniformly to the actual safe area, excluding system bars and cutouts on all four sides. Native safe-area guest sizing is enabled for new installs, calculated on the next Windows start and aligned to four pixels. Native aspect ratios remain experimental; toggle native resolution off to return to the original 1440×2560 guest mode. No stretching or content crop is intentional. The gear and internal Windows navigation are retained.
- Touch maps against the measured fitted surface, not the full device. Orientation/surface changes cancel active gestures. Pending consecutive move-only inputs collapse to their latest position; press, release, cancel and command boundaries are retained. This avoids queued stale moves when a kernel is slow.
- Existing genuine guest vibration requests continue to reach Android's vibrator. An independent host switch and Android's touch-vibration preference gate forwarding. Disabling stops the active motor. No artificial vibration for every screen tap.
- Separate application ID (`run.w10m.app.cronch`), distinct launcher name with the original upstream blue icon and update repository avoid replacing the upstream app. It is a separate installation, not an in-place update; source QA and device results determine any later release.

## Host checks

```sh
kotlinc app/src/main/kotlin/run/w10m/app/DisplayGeometry.kt app/probe/DisplayGeometryTest.kt -include-runtime -d /tmp/windroid-display-tests.jar
java -jar /tmp/windroid-display-tests.jar
python3 scripts/check_tree.py
```

3,111 host checks in the above suite exercise portrait/landscape/aspect fit, cutout and bar dimensions, edge/center hit coordinates, monotonic maps, bounds, move coalescing and order across input boundaries. In a synthetic blocked-writer run, 1,000 pending consecutive MOVE updates retained one pending entry and the latest event timestamp/position. This is queue behavior, **not** an end-to-end FPS or latency measurement.

Physical Android rotation, Windows layout at native mode, touch and guest haptics need testing on an arm64 4 KB page phone. Upstream guest display-mode APIs are incomplete. No claims of Android 17 or handset performance validation without device evidence. Initial changes drafted with GPT.

## 中文说明

CRONCH 测试分支保留原项目 GPL-3.0 许可、作者及历史。APK 不包含 Windows 镜像；请使用合法获得的兼容镜像。Android 端支持系统旋转，并保留状态栏及导航栏；显示区域按比例适配安全范围，触摸坐标随显示尺寸转换。Windows 来宾系统的分辨率仍在启动时确定，横屏仅代表宿主适配，尚未验证来宾系统实时横屏重排。原生安全区域分辨率在重新启动 Windows 后生效，也可关闭恢复 1440×2560。仅合并连续待处理移动事件，不丢弃按下、抬起及取消事件。振动开关仅转发 Windows 的真实请求，并尊重 Android 振动设置。使用独立安装包名，保留原项目图标，不能覆盖原版。实机尚需验证。
