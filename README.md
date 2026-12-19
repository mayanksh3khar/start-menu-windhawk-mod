# Start Menu Widgets

Build your own Start menu layout with **20 custom widgets** and **native Windows widgets**. Keep your tasks, music controls, and PC stats together.

**Compatibility** — Successfully tested only on Windows 11 26H2 (x64).

## Previews

**Dark mode**

![Start menu widget grid in dark mode](https://raw.githubusercontent.com/mayanksh3khar/start-menu-windhawk-mod/refs/heads/main/screenshots/Screenshot%202026-12-17%20231854.png)

**Light mode**

![Start menu widget grid in light mode](https://raw.githubusercontent.com/mayanksh3khar/start-menu-windhawk-mod/refs/heads/main/screenshots/Screenshot%202026-12-17%20231914.png)

## Set up your layout

1. Open Start and select **Edit widgets** next to the **Widgets** heading.
2. Choose a grid size, add widgets, and arrange the tiles.
3. Select **Done** to keep your layout.

## Custom widgets

### Everyday essentials

- **Profile** shows your Windows account picture and name. Select it to open account settings.
- **Weather** shows the temperature, conditions, sunrise and sunset. Enable online weather in the mod settings to get started.
- **Clock** shows the current time.
- **Quick launch** opens apps you've used recently.
- **Quick Toggle** gives you controls for Wi-Fi, Bluetooth, dark mode, and more.

### Tasks and focus

- **Notes** lets you jot down ideas and edit them right in Start.
- **To-Do** keeps your tasks on this PC. Select **+**, type a task, then press **Enter** or select the check mark.
- **Clipboard history** lets you reuse items you've copied recently.
- **Timer** counts down from a time you set.
- **Stopwatch** tracks elapsed time. Pause, resume, or reset it as needed.
- **Pomodoro Timer** pairs 25 minutes of focus with a 5-minute break. Every fourth break lasts 15 minutes. Pause to access **Reset**.

### Music and audio

- **Music** shows what's playing. Pause, resume, or skip tracks.
- **Lyrics** displays each line in time with the music.
- **Audio Mixer** controls the overall volume and each app's volume. Pin favorite apps to the top or switch audio outputs.

> **Lyrics setup** requires Spotify desktop with Spicetify and the ivLyrics overlay enabled.
>
> **Switching audio outputs** changes the Windows default for both playback and calls.

### Photos and wallpaper

- **Photos** displays pictures from your PC. Hover over the widget and select the pencil to choose a folder.
- **Wallpaper** lets you browse Wallhaven or a local folder and set an image as your desktop background.

### PC performance

Windhawk runs a separate helper process for PC stats and the Photos and Wallpaper folder pickers. It starts and stops with the mod.

- **CPU** shows how busy your processor is.
- **GPU** shows how busy your graphics processor is.
- **RAM** shows how much memory your PC is using.
- **Network** shows current download and upload speeds.

## Native Windows widgets (optional)

Custom widgets need no extra setup. For native widgets such as **Phone Link**, disable the mod and install the two x64 libraries below.

### Install with PowerShell

[Review the installer](https://github.com/mayanksh3khar/start-menu-windhawk-mod/blob/c4e942741ac5aec09893545b745fdd4c961e2338/scripts/install-adaptive-cards.ps1), then run this command in 64-bit PowerShell and approve the administrator prompt.

```powershell
iex (irm 'https://raw.githubusercontent.com/mayanksh3khar/start-menu-windhawk-mod/c4e942741ac5aec09893545b745fdd4c961e2338/scripts/install-adaptive-cards.ps1')
```

The installer checks each DLL's SHA-256 hash and Microsoft signature. Wait for **Adaptive Cards installed**. If the destination already exists, follow the removal steps before reinstalling.

### Install manually

1. Download [AdaptiveCards.ObjectModel.Uwp 1.2.3](https://www.nuget.org/packages/AdaptiveCards.ObjectModel.Uwp/1.2.3) and [AdaptiveCards.Rendering.Uwp 3.2.9](https://www.nuget.org/packages/AdaptiveCards.Rendering.Uwp/3.2.9) from NuGet. Rename each `.nupkg` to `.zip` and extract it.
2. From each package's `runtimes\win10-x64\native` folder, copy just the matching DLL to a new folder named `StartMenuWidgets.AdaptiveCards` under `%ProgramFiles%`. Use a copy, not a move, so the files inherit the protected folder permissions.
3. In an administrator PowerShell window, set the owner of the new folder and both files to Administrators.

```powershell
$dir = Join-Path $env:ProgramFiles 'StartMenuWidgets.AdaptiveCards'
icacls $dir /setowner '*S-1-5-32-544'
icacls "$dir\AdaptiveCards.ObjectModel.Uwp.dll" /setowner '*S-1-5-32-544'
icacls "$dir\AdaptiveCards.Rendering.Uwp.dll" /setowner '*S-1-5-32-544'
```

The mod checks ownership, permissions and exact file hashes before loading. If these checks fail, use the installer above.

### Add and remove widgets

Re-enable the mod and choose **Edit widgets** > **Native Widgets**. Choose a widget and select **Done** to register it with Windows. **Discard** cancels the edit.

Remove a native widget and select **Done** to request deletion of its Windows widget instance. Copies share an instance until you remove the last copy. Each time the mod unloads normally, it asks Windows to delete its native widget instances and releases the Adaptive Cards libraries when safe. This can happen during updates, reloads, disabling, uninstalling or exiting Windhawk. The next time the mod loads, it recreates widgets from the saved layout. Provider-specific settings may reset. Windows may retain instances if the service is unavailable or deletion fails.

### Remove or reinstall the libraries

Disable or uninstall the mod first. Open **PowerShell as administrator** and run these commands together. They briefly close Start and delete the entire `StartMenuWidgets.AdaptiveCards` folder.

```powershell
Set-Location -LiteralPath $env:ProgramFiles -ErrorAction Stop
Stop-Process -Name StartMenuExperienceHost -Force
Remove-Item -LiteralPath "$env:ProgramFiles\StartMenuWidgets.AdaptiveCards" -Recurse -Force
Start-Process "$env:windir\SystemApps\Microsoft.Windows.StartMenuExperienceHost_cw5n1h2txyewy\StartMenuExperienceHost.exe"
```

To reinstall, repeat either installation method.

## Privacy and network usage

- **Weather is off by default.** Turn on **Enable online weather** and enter a city, or allow IP location. If you enter a city, only Open-Meteo receives the city name for lookup. With an empty city and IP location enabled, ipwho.is estimates your location from your IP address. Open-Meteo receives the resulting coordinates for forecasts and air quality. Weather icons load from a pinned Microsoft Fluent Emoji commit via jsDelivr (`cdn.jsdelivr.net`). The 400px-wide backgrounds load from a pinned commit in the author’s GitHub repository (`raw.githubusercontent.com`). The mod downloads images only as needed by visible Weather tiles and reuses cached copies.
- **Weather refreshes** when its tile is visible and cached data is stale. The default interval is 15 minutes. Location is reused for up to six hours. Failed requests can retry after a minute. Requests already in progress may finish after Start closes.
- **Wallpaper** starts in local mode. Use the source button to opt into Wallhaven. Online mode requests image lists and previews while browsing, advances about once a minute while visible, and downloads a full image when you select **Apply**. Your source choice is saved.
- **Music and Lyrics** can display Spotify artwork. The ivLyrics listener receives lyrics and playback updates on this PC while a lyrics view is visible. If you set a forwarding port, the listener and local desktop relay also run when Start is closed. The default listener is 127.0.0.1 on port 15000. Set the forwarding port to 0 to stop background forwarding.
- **CPU temperature** requests sensor data from your configured LibreHardwareMonitor URL at most once every two seconds while the CPU tile is visible. Leave the URL blank to disable it.
- **Native widgets** use the Windows Widgets service. Providers can supply remote images and links. Native card `Action.OpenUrl` buttons open only HTTP and HTTPS links. The mod blocks other protocols and logs only the scheme name for troubleshooting. The installer downloads libraries from NuGet. The PowerShell command and the previews above use GitHub. Online services can see your IP address when you connect.
- **Quick launch** tracks newly opened app windows while the widget is in your saved layout, even when Start is closed. It keeps up to 16 recent apps locally. Remove the widget and select **Done** to stop tracking. Your existing history is kept.

## Local storage

Windhawk's mod storage is shared across Windows accounts. The mod separates layouts, folder choices and preferences by Windows account ID (SID). These settings remain in shared Windhawk storage and may be accessible to other accounts.

The mod uses Windows file permissions to protect **notes.json**, **tasks.json**, Quick Launch history, cached app icons and downloaded wallpapers under `Users/<SID>/`. Use a drive that supports Windows permissions, such as NTFS. If the mod cannot verify the folder's owner or permissions, it skips the affected storage operations. Quick Launch only launches packaged apps or existing local desktop executables.

All accounts share the weather image cache in **Weather/Icons** and **Weather/Backgrounds** under the mod storage folder. All 18 images together use about 522 KiB. To refresh an image, disable the mod and delete its cached copy. The mod downloads it again when needed. Forecasts and air quality still require an internet connection.

Downloaded desktop backgrounds go in **Users/<SID>/Wallpaper**. Before uninstalling, save any notes, tasks or backgrounds you want to keep and switch Windows to a background outside the mod folder.

## Changes to Windows settings

Quick Toggle can change Wi-Fi, Bluetooth, airplane mode, dark mode, the power plan, mute and audio output. **Night light** directly updates the current user’s Windows CloudStore registry data on recognized formats. Audio Mixer can change app volumes. Selecting an output in either widget changes the Windows default for multimedia, system sounds and communications. **Apply** changes your desktop wallpaper. These choices remain in effect after you disable or uninstall the mod.

**Recycle Bin** requires a second click within four seconds to empty it. This permanently removes the items in the bin.
