# Start Menu Widgets

Build your own Start menu layout with **20 custom widgets** and **native Windows widgets**. Keep your tasks, music controls, and PC stats together.

## Previews

**Dark mode**

![Start menu widget grid in dark mode](screenshots/Screenshot%202026-12-17%20231854.png)

**Light mode**

![Start menu widget grid in light mode](screenshots/Screenshot%202026-12-17%20231914.png)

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

## Native Windows widgets

To add widgets from installed apps, such as **Phone Link**, install the Microsoft Adaptive Cards libraries once. You can skip this step if you only use custom widgets.

1. Disable **Start Menu Widgets** in Windhawk.
2. Open **PowerShell** and run the command below. Approve the administrator prompt if it appears.

```powershell
iex (irm 'https://raw.githubusercontent.com/mayanksh3khar/windhawk-mods/main/scripts/install-adaptive-cards.ps1')
```

The [setup script](scripts/install-adaptive-cards.ps1) downloads both libraries from NuGet into `%ProgramData%\AdaptiveCards`.

When you see **Adaptive Cards installed**, re-enable the mod. Open Start, select **Edit widgets** > **Native Widgets**, choose a widget, and select **Save**.

## Reinstall or remove the libraries

Running the setup command again overwrites matching package files. For a clean reinstall, disable the mod, remove `%ProgramData%\AdaptiveCards`, and repeat the setup steps above.

Uninstalling the mod leaves the libraries in place. Only remove the folder if no other apps or mods use it.
