# WinDroid CRONCH display QA — 0.8.1-cronch2

GPL-3.0 fork of [WindySha/WinDroid](https://github.com/WindySha/WinDroid), itself based on PocketNT. The 0.8.1 port preserves upstream Android-app tiles, opt-in Home integration, Windows App Settings, wider tiles and the upstream rendering/kernel improvements. The inherited generic release publisher excludes CRONCH tags to avoid overriding the verified image source. The existing upstream license, credits, and source history remain. No proprietary Windows image is included or downloaded by the build. The runtime is pinned to upstream image release v0.7.6, matching the official 0.8.1 update manifest. Use a legally obtained compatible image, as described in the upstream documentation.

- Android host orientation follows the system setting (portrait or landscape). Existing Windows session and guest dimensions stay intact: guest mode is fixed at startup. A landscape host can therefore display an upright guest with pillarboxing; this does **not** claim Windows shell landscape reflow or live guest rotation.
- Status and navigation bars remain visible. The display is fitted uniformly to the actual safe area, excluding system bars and cutouts on all four sides. Native safe-area guest sizing is enabled for new installs, calculated on the next Windows start and aligned to four pixels. Native aspect ratios remain experimental; toggle native resolution off to return to the original 1440×2560 guest mode. No stretching or content crop is intentional. The gear and internal Windows navigation are retained.
- Touch maps against the measured fitted surface, not the full device. Orientation/surface changes cancel active gestures. Pending consecutive move-only inputs collapse to their latest position; press, release, cancel and command boundaries are retained. This avoids queued stale moves when a kernel is slow.
- Existing genuine guest vibration requests continue to reach Android's vibrator. An independent host switch and Android's touch-vibration preference gate forwarding. Disabling stops the active motor. No artificial vibration for every screen tap.
- Separate performance-test application ID (`run.w10m.app.cronch.perf`), distinct launcher name with the original upstream blue icon and update repository avoid replacing the upstream app. It is a separate installation, not an in-place update; source QA and device results determine any later release.

## Experimental render workload modes

Native safe-area and classic 1440×2560 remain available and existing defaults are preserved. Balanced 1080×1920 reduces the pixel count by 43.75% versus classic; Light 720×1280 reduces it by 75%. These are arithmetic workload estimates, not measured speed gains. In the two lower modes, auto refresh caps the guest target at 60 Hz (or the display's lower rate); explicit refresh choices take precedence. Changes apply to the next guest boot. No dynamic guest landscape reflow is introduced. Physical device compatibility and animation frame pacing need A/B testing on the Xiaomi; this independent test package avoids replacing the existing CRONCH installation.

## Host checks

```sh
kotlinc app/src/main/kotlin/run/w10m/app/DisplayGeometry.kt app/probe/DisplayGeometryTest.kt -include-runtime -d /tmp/windroid-display-tests.jar
java -jar /tmp/windroid-display-tests.jar
python3 scripts/check_tree.py
```

5,197 host checks in the above suite exercise portrait/landscape/aspect fit, cutout and bar dimensions, edge/center hit coordinates, monotonic maps, bounds, move coalescing and order across input boundaries. In a synthetic blocked-writer run, 1,000 pending consecutive MOVE updates retained one pending entry and the latest event timestamp/position. This is queue behavior, **not** an end-to-end FPS or latency measurement.

Physical Android rotation, Windows layout at native mode, touch and guest haptics need testing on an arm64 4 KB page phone. Upstream guest display-mode APIs are incomplete. No claims of Android 17 or handset performance validation without device evidence. Initial changes drafted with GPT.

## 中文说明

CRONCH 测试分支保留原项目 GPL-3.0 许可、作者及历史。APK 不包含 Windows 镜像；请使用合法获得的兼容镜像。Android 端支持系统旋转，并保留状态栏及导航栏；显示区域按比例适配安全范围，触摸坐标随显示尺寸转换。Windows 来宾系统的分辨率仍在启动时确定，横屏仅代表宿主适配，尚未验证来宾系统实时横屏重排。原生安全区域分辨率在重新启动 Windows 后生效，也可关闭恢复 1440×2560。仅合并连续待处理移动事件，不丢弃按下、抬起及取消事件。振动开关仅转发 Windows 的真实请求，并尊重 Android 振动设置。使用独立安装包名，保留原项目图标，不能覆盖原版。实机尚需验证。

## CRONCH3 isolated QA
- New downloads are verified using the existing pack checks, then copied into the public Android Downloads/WinDroid folder before private-image cleanup. Low storage or a failed copy must not prevent guest installation. No Windows image is bundled.
- Render-thread frame mailbox aligns drawing to display ticks, coalesces damage, clips rectangles and fully refreshes on a new frame buffer. Host burst tests verify bounded queued draws; phone FPS is not yet measured.
- Separate package ID protects existing guest files from incompatible debug signing keys. Import a saved pack via the existing picker; guest state is not migrated automatically.

## CRONCH4 landscape experiment
Changes the active guest display dimensions over the existing host resize protocol, not a transform of a portrait bitmap. Portrait and landscape have equal pixel counts for the chosen mode. Screen monitor metrics, DXGI mode queries and panel measurements follow current guest dimensions; the first accepted frame after mode change is a full refresh. Touch is blocked while the guest announces the new frame geometry. Android app pages no longer request a forced portrait orientation.
This is a separate, debug-signed QA app. Windows 10 Mobile's own shell/app orientation behavior, rotation manager and DWM swapchain recreation still require a real-device check. No Windows files are bundled. This is not a claim of verified shell reflow.

## CRONCH6 stutter investigation
The host HUD distinguishes damage notifications from buffer submissions; neither is panel presentation FPS. The existing guest scanout diagnostics (CPU time, flip spacing and copying) run when the HUD is enabled, without full verbose logging. Navigation detection is deferred and coalesced, and a failed render invalidates damage for the next update. Responsive frame delivery is opt-in: 2 ms maximum batching instead of 6 ms; it can raise CPU consumption. Same GPU selection/backoff and guest image as CRONCH5. Compare the same scene with GPU off/on, then responsive delivery off/on at the same resolution and refresh. No measured phone speedup claimed.
