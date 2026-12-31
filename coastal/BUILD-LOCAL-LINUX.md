# Build Frozen Wasteland APK locally (Linux Mint) — for Justin's local AI

For map editing, FRM sprites, DAT packing and 3D rendering tools, see [TOOLS-LOCAL-LINUX.md](TOOLS-LOCAL-LINUX.md).

Written Dec 31, 2026. These steps mirror `.github/workflows/maine-coastal.yml`, which built the
last good APK (commit 9a85a24). Run everything from Justin's clone:
`~/Projects/frozen-wasteland` (the app lives in `coastal/`).

## Rules for the AI
- Verify before installing. Do not reinstall tools that already work (`adb` already works).
- Never commit `.dat` files, `color.pal`, keystores or APKs. Never touch original Fallout 2 data.
- Do not push to GitHub unless Justin says so.
- Stop and report the exact error if a step fails. Don't guess-fix the engine.

## 1. Update the repo
```bash
cd ~/Projects/frozen-wasteland && git status && git pull --ff-only
```

## 2. One-time tools (check first, install only what's missing)
```bash
java -version; ls /usr/lib/jvm; echo "ANDROID_HOME=$ANDROID_HOME"; which sdkmanager adb python3
```
Needed: JDK 11 (Gradle build) and JDK 17 (sdkmanager), python3, unzip.
```bash
sudo apt install -y openjdk-17-jdk python3 unzip
sudo apt install -y openjdk-11-jdk || echo "No JDK 11 in apt: install Temurin 11 from https://adoptium.net (apt repo or tarball)"
```
Android command-line tools (skip if `sdkmanager` already exists):
```bash
mkdir -p ~/Android/Sdk/cmdline-tools && cd ~/Android/Sdk/cmdline-tools
# get the current "Command line tools only" Linux zip from https://developer.android.com/studio#command-tools
unzip commandlinetools-linux-*_latest.zip && mv cmdline-tools latest
echo 'export ANDROID_HOME=$HOME/Android/Sdk' >> ~/.bashrc
echo 'export PATH=$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$PATH' >> ~/.bashrc
source ~/.bashrc
```
Exact SDK pieces the project pins (run with JDK 17 active):
```bash
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64
yes | sdkmanager --licenses
sdkmanager 'platforms;android-32' 'build-tools;32.0.0' 'ndk;23.1.7779620' 'cmake;3.22.1'
```

## 3. Preflight check
```bash
cd ~/Projects/frozen-wasteland/coastal && python3 tests/preflight.py
```

## 4. Build the ARM64 debug APK (JDK 11, Gradle 7.3.3 wrapper)
```bash
cd ~/Projects/frozen-wasteland/coastal/engine/os/android
export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64   # or your Temurin 11 path
bash gradlew --no-daemon assembleDebug
```
Output: `app/build/outputs/apk/debug/app-debug.apk`

Verify it:
```bash
APK=app/build/outputs/apk/debug/app-debug.apk
$ANDROID_HOME/build-tools/32.0.0/apksigner verify --verbose "$APK"
unzip -Z1 "$APK" | grep -Fx 'lib/arm64-v8a/libfallout2-ce.so'
```

## 5. Install on the phone (device R58T814KE6X)
```bash
adb devices
adb -s R58T814KE6X install -r app/build/outputs/apk/debug/app-debug.apk
```
Package: `org.maine.frozenwasteland.yorkalpha32.debug`.

If install fails with `INSTALL_FAILED_UPDATE_INCOMPATIBLE`: the phone has the GitHub-built APK,
signed with a different debug key. Uninstalling removes the app's imported data and saves, so
ASK JUSTIN FIRST, then:
```bash
adb -s R58T814KE6X uninstall org.maine.frozenwasteland.yorkalpha32.debug
adb -s R58T814KE6X install app/build/outputs/apk/debug/app-debug.apk
```
After that, local builds update in place with `install -r`.

## 6. Game data for import
Put these together in one folder on the phone and import from the app:
- `coastal/Game-Data/patch001.dat`
- `coastal/Game-Data/ddraw.ini`
- `maine-indexes.dat` (not in the repo; Justin has it from RPG Bot, Dec 27)

```bash
adb -s R58T814KE6X push ~/Projects/frozen-wasteland/coastal/Game-Data/patch001.dat /sdcard/Download/MFW/
adb -s R58T814KE6X push ~/Projects/frozen-wasteland/coastal/Game-Data/ddraw.ini /sdcard/Download/MFW/
adb -s R58T814KE6X push ~/Downloads/maine-indexes.dat /sdcard/Download/MFW/
```

## 7. If it crashes, grab the log
```bash
adb -s R58T814KE6X logcat -c
# start the game on the phone, reproduce the crash, then:
adb -s R58T814KE6X logcat -d > ~/mfw-crash.log
```
