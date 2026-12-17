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
- **Weather** shows the temperature, current conditions, and sunrise and sunset times.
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

- **CPU** shows how busy your processor is.
- **GPU** shows how busy your graphics processor is.
- **RAM** shows how much memory your PC is using.
- **Network** shows current download and upload speeds.

## Native Windows widgets (optional)

Custom widgets need no extra setup. For native widgets such as **Phone Link**, disable the mod and install the two x64 libraries below. If you used the older installer, reinstall once. The mod no longer loads libraries from ProgramData or a custom folder.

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

Remove a native widget and select **Done** to request deletion of its Windows widget instance. Copies share an instance until you remove the last copy. Disabling the mod keeps saved widgets. Before uninstalling, remove native widgets and save while the Widgets service is available. Windows may retain instances from earlier versions or failed deletion requests.

### Remove or reinstall the libraries

Disable or uninstall the mod. Delete only `AdaptiveCards.ObjectModel.Uwp.dll` and `AdaptiveCards.Rendering.Uwp.dll` from `%ProgramFiles%\StartMenuWidgets.AdaptiveCards`, then remove the folder if empty. The older `%ProgramData%\AdaptiveCards` installation is left untouched. Remove its package folders only if no other software uses them. To reinstall, repeat either installation method.

## Privacy and network usage

- **Weather** uses Open-Meteo for forecasts and air quality. If you leave **Weather city** blank, the mod uses ipwho.is to estimate your location from your IP address. Enter a city to skip that lookup. Weather images come from Unsplash and jsDelivr.
- **Wallpaper** downloads online images from Wallhaven. You can also choose a local folder.
- **Music and lyrics** can load artwork from Spotify. The ivLyrics connection and optional overlay forwarding use local ports on your PC.
- **CPU temperature** uses the LibreHardwareMonitor URL you configure. Leave it blank to disable this feature.
- **Native widgets** use libraries downloaded from NuGet. The PowerShell method also downloads the setup script from GitHub.
