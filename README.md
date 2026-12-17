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
3. Select **Save** to keep your layout.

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

Custom widgets work without this setup. To add Windows widgets such as **Phone Link**, disable the mod in Windhawk and choose one installation method below.

### Install with PowerShell

[Review the setup script](https://github.com/mayanksh3khar/windhawk-mods/blob/a89e100ce5abcc146801d55ad800f498393cc0ae/scripts/install-adaptive-cards.ps1), then run this command in PowerShell. Approve the administrator prompt if it appears.

```powershell
iex (irm 'https://raw.githubusercontent.com/mayanksh3khar/windhawk-mods/a89e100ce5abcc146801d55ad800f498393cc0ae/scripts/install-adaptive-cards.ps1')
```

The script downloads the latest stable versions of both Adaptive Cards packages from NuGet. Wait for **Adaptive Cards installed** before re-enabling the mod.

### Install manually

1. Download the latest stable package from each NuGet page using **Download package** — [AdaptiveCards.ObjectModel.Uwp](https://www.nuget.org/packages/AdaptiveCards.ObjectModel.Uwp/) and [AdaptiveCards.Rendering.Uwp](https://www.nuget.org/packages/AdaptiveCards.Rendering.Uwp/).
2. Change each file extension from `.nupkg` to `.zip`. In File Explorer, open `%ProgramData%` and create the `AdaptiveCards` folder if needed.
3. Extract each archive into its own folder inside `AdaptiveCards`, using the package names below without version numbers. Keep the folder structure intact.

Check that these files exist under `%ProgramData%\AdaptiveCards` (paths shown relative to that folder).

- `AdaptiveCards.ObjectModel.Uwp\runtimes\win10-x64\native\AdaptiveCards.ObjectModel.Uwp.dll`
- `AdaptiveCards.Rendering.Uwp\runtimes\win10-x64\native\AdaptiveCards.Rendering.Uwp.dll`

### Add a Windows widget

After either installation method, re-enable the mod. Open Start, select **Edit widgets** > **Native Widgets**, choose a widget, and select **Save**. Available widgets depend on your installed apps.

### Remove or reinstall the libraries

Uninstalling the mod leaves the libraries on your PC. Disable or uninstall the mod first. If no other apps or mods use these libraries, delete the two package folders listed above from `%ProgramData%\AdaptiveCards`. Remove the parent folder only if it is empty. For a clean reinstall, repeat either installation method.

## Privacy and network usage

- **Weather** uses Open-Meteo for forecasts and air quality. If you leave **Weather city** blank, the mod uses ipwho.is to estimate your location from your IP address. Enter a city to skip that lookup. Weather images come from Unsplash and jsDelivr.
- **Wallpaper** downloads online images from Wallhaven. You can also choose a local folder.
- **Music and lyrics** can load artwork from Spotify. The ivLyrics connection and optional overlay forwarding use local ports on your PC.
- **CPU temperature** uses the LibreHardwareMonitor URL you configure. Leave it blank to disable this feature.
- **Native widgets** use libraries downloaded from NuGet. The PowerShell method also downloads the setup script from GitHub.
