# How to install Max Payne Mobile 1.7 on an older Android device

MP:N needs your own copy of **Max Payne Mobile 1.7 (64-bit)**. This guide shows how to install it from Google Play on an older phone or tablet, back it up and copy it to your Quest.

## You need

- A 64-bit device with Android 11 or older (recommended) and about 3 GB of free space
- A Google account that owns the game
- For the backup: a PC, a USB cable and [SDK Platform-Tools](https://developer.android.com/tools/releases/platform-tools)

## Step 1: Install the game

1. On the older device, sign in to the Google account that owns the game.
2. Open Google Play and find **Max Payne Mobile** by Rockstar Games.
3. Tap **⋮** in the top corner and untick **Enable auto update**.
4. Tap **Install**. If 1.7 is already installed, don't tap **Update**.
5. Launch the game once so it can download its data (OBB).

## Step 2: Check the version

Open **Settings > Apps > Max Payne** and look for the version number.

- **1.7**: continue to Step 3.
- **2.1.131**: Google Play considers your device compatible with the new version. You can't switch to 1.7 there. You can play this version on the device, but MP:N needs 1.7.

## Step 3: Connect the device to your PC

1. In **Settings > About phone**, tap **Build number** 7 times.
2. Turn on **USB debugging** in **Developer options**.
3. Connect the cable, open PowerShell in the `platform-tools` folder, run this command and accept the prompt on the device:

```powershell
.\adb devices
```

## Step 4: Back up the APK and OBB

1. Find the APK:

```powershell
.\adb shell pm path com.rockstar.maxpayne
```

2. Copy it, replacing the path with yours (without `package:`):

```powershell
.\adb pull "/data/app/YOUR_PATH/base.apk" maxpayne-1.7.apk
```

3. Copy the OBB folder:

```powershell
.\adb pull /sdcard/Android/obb/com.rockstar.maxpayne
```

Keep both together. An OBB from another version may not work.

## Step 5: Copy the game to your Quest for MP:N

1. Disconnect the older device and connect the Quest to the PC. Put the headset on and allow USB debugging ([developer mode](https://developers.meta.com/horizon/documentation/native/android/mobile-device-setup/) must be on).
2. Copy the APK and the OBB to the headset's `Download` folder:

```powershell
.\adb push maxpayne-1.7.apk /sdcard/Download/
```

```powershell
.\adb push com.rockstar.maxpayne /sdcard/Download/
```

3. In the headset, start MP:N. The setup window finds the files. Select **Install selected** and then **PLAY**.

Do not rename the `.obb` file. Its name must stay `main.<number>.com.rockstar.maxpayne.obb`.

## Restore it later, or on another device you own

1. Install the APK:

```powershell
.\adb install maxpayne-1.7.apk
```

2. Copy the OBB folder before the first launch:

```powershell
.\adb push com.rockstar.maxpayne /sdcard/Android/obb/
```

3. Sign in to the same Google account, go online and start the game.
4. Turn off auto-update again, or Google Play may replace 1.7.

## Common problems

- **MP:N says the APK is not the 64-bit one:** The older device is probably 32-bit. Use a 64-bit device.
- **MP:N found the APK, but not its `.obb` file:** Copy the `.obb` file to the headset's `Download` folder and check that it hasn't been renamed.
- **"App not installed":** A newer version may already be installed. Uninstall it first, but note that this may delete your saves.
- **The game downloads data again:** Check that the `.obb` files are directly inside `Android/obb/com.rockstar.maxpayne/` and haven't been renamed.
- **License error:** Use the account that bought the game.
- **Crash on launch on a phone with Android 12 or newer:** Use 2.1.131 on that phone instead.

Please use only your own copy and don't share the game files.
