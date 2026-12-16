// ==WindhawkMod==
// @id              start-menu-widgets
// @name            Start Menu Widgets
// @description     One mod for the whole custom Start menu: profile, music, weather, system stats (NET/RAM/CPU/GPU), clock, stopwatch, timer, quick launch and wallpaper tiles
// @version         0.4
// @author          you
// @include         StartMenuExperienceHost.exe
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -DWINRT_NO_MAKE_DETECTION -DWINRT_NO_MODULE_LOCK -lole32 -loleaut32 -lruntimeobject -lwinmm -lshell32 -lgdi32 -ldwmapi -lwinhttp -lpdh -ldxgi -ladvapi32 -lws2_32 -lusp10 -ldwrite -lpowrprof -luuid -DWIN32_LEAN_AND_MEAN
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Start Menu Widgets

Adds a widget grid above Recommended in the Start menu.
This single mod replaces the old "Start Menu Widgets", "Start Menu Media Widget",
"Start Menu Weather Widget" and "Start Menu System Stats" mods - disable those.

Select **Edit widgets** beside the Widgets heading to arrange tiles, change the grid
size, or add custom and native widgets. Select **Save** to keep the layout.

The mod loads into two processes:
- **StartMenuExperienceHost.exe** draws every widget.
- **explorer.exe** hosts the wallpaper folder picker and the system-stats collector (performance counters, GPU
  and optional CPU temperature are not reachable from the sandboxed Start menu).
  It hands each sample to the Start menu over a named pipe. No files are written.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- lyrics:
  - port: 15000
    $name: Widget listening port
    $description: Set the same port in the Spotify ivLyrics overlay output settings.
  - forwardPort: 0
    $name: Forward to desktop overlay port
    $description: Enter the local port used by the standalone overlay (1024-65535, for example 15001). Use a different port from the widget. Set to 0 to disable forwarding.
    $min: 0
    $max: 65535
  - previous: 1
    $name: Previous lines
  - next: 1
    $name: Next lines
  - karaoke: true
    $name: Animate timed words
  - size: 18
    $name: Font size
  - family: Segoe UI
    $name: Font family
    $format: fontFamily
  - style: Bold
    $name: Font style
    $description: Save a font family change, then reopen this list to see its installed faces.
    $dynamicSelect: true
  - inactiveOpacity: 50
    $name: Inactive lyric opacity (%)
    $min: 0
    $max: 100
    $format: slider
  $name: Spotify lyrics
  $description: Requires Spotify desktop with Spicetify and ivLyrics installed, overlay output enabled, and the configured loopback port available.
- cardLibraryFolder: "%ProgramData%\\AdaptiveCards"
  $name: Adaptive Cards library folder
  $description: Folder containing the AdaptiveCards.ObjectModel.Uwp and AdaptiveCards.Rendering.Uwp DLLs for this architecture.
- networkAdapter: ""
  $name: Network adapter filter
  $description: Leave empty to add up all physical adapters. Otherwise enter part of an adapter name, for example I211 or Wi-Fi.
- gpuName: ""
  $name: GPU name filter
  $description: Leave empty to use the GPU with the most dedicated memory. Otherwise enter part of its name, for example 6800.
- lhmUrl: ""
  $name: LibreHardwareMonitor data URL (optional)
  $description: Only used for the CPU temperature. Turn on Remote Web Server in LibreHardwareMonitor and enter http://localhost:8085/data.json here. Leave empty to hide the CPU temperature.
- city: ""
  $name: Weather city
  $description: Leave empty to detect your approximate location from your IP address
- units: celsius
  $name: Temperature unit
  $options:
  - celsius: Celsius
  - fahrenheit: Fahrenheit
- aqiStandard: us
  $name: Air quality scale
  $options:
  - us: US AQI
  - european: European AQI
- refreshMinutes: 15
  $name: Weather refresh interval (minutes)
*/
// ==/WindhawkModSettings==

#include <winsock2.h>
#include <windows.h>
#include <dwrite.h>
#undef GetCurrentTime


#include <winstring.h>
#include <inspectable.h>


#include <pdh.h>
#include <pdhmsg.h>
#include <dxgi.h>
#include <sddl.h>
#include <winhttp.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.Numerics.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Media.Animation.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>

#include <winrt/Windows.Security.Cryptography.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.Documents.h>

#include <mmsystem.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <powrprof.h>
#include <winrt/Windows.Devices.Radios.h>

#ifdef small
#undef small   // rpcndr.h macro; the media code has a variable with that name
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <functional>
#include <initializer_list>
#include <map>
#include <sstream>
#include <iomanip>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <usp10.h>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

using namespace winrt;
using namespace winrt::Windows::UI::Xaml;
using namespace winrt::Windows::UI::Xaml::Controls;
using namespace winrt::Windows::UI::Core;
using namespace winrt::Windows::ApplicationModel::Core;

// ---------- Layout ----------
static const double kTile = 156, kColumnGap = 28, kRowGap = 48;
static const int kCols = 4, kRows = 4;
static const wchar_t* kRootName = L"WH_WidgetsRoot";
static const wchar_t* kNs = L" xmlns=\"http://schemas.microsoft.com/winfx/2006/xaml/presentation\"";

// ---------- Helpers ----------

static std::wstring Tb(const wchar_t* name, const wchar_t* text, bool temp) {
    std::wstring s = LR"X(<TextBlock Name=")X";
    s += name;
    s += LR"X(" Text=")X";
    s += text;
    s += LR"X(" FontSize="10" Foreground="White" Opacity="0.75" VerticalAlignment="Center")X";
    if (temp) s += LR"X( Margin="3,0,0,0")X";
    s += L" />";
    return s;
}

static std::wstring Info(const wchar_t* icon, const wchar_t* name, const wchar_t* text, bool second,
                         const wchar_t* tempName = nullptr, const wchar_t* temp = nullptr) {
    std::wstring s = second ? LR"X(<StackPanel Orientation="Horizontal" Margin="0,1,0,0">)X"
                            : LR"X(<StackPanel Orientation="Horizontal">)X";
    s += LR"X(<TextBlock Text=")X";
    s += icon;
    s += LR"X(" FontFamily="Segoe Fluent Icons" FontSize="10" Foreground="White" Opacity="0.75" VerticalAlignment="Center" Margin="0,0,3,0" />)X";
    s += Tb(name, text, false);
    if (tempName) s += Tb(tempName, temp, true);
    s += L"</StackPanel>";
    return s;
}

// Shared template for NET / RAM / CPU / GPU tiles.
static std::wstring StatTile(const std::wstring& p, const wchar_t* title, const wchar_t* fill,
                             const wchar_t* line, bool send, const std::wstring& line1,
                             const std::wstring& line2) {
    std::wstring s = L"<Grid>";
    s += LR"X(<Border Name=")X"; s += p;
    s += LR"X(Bg" CornerRadius="8" Background="#191919" />)X";
    s += LR"X(<Viewbox Stretch="Fill" IsHitTestVisible="False"><Canvas Width="152" Height="152"><Path Stroke="#2C2C2C" StrokeThickness="1" Data="M0,19.5 H152 M0,38.5 H152 M0,57.5 H152 M0,76.5 H152 M0,95.5 H152 M0,114.5 H152 M0,133.5 H152" /></Canvas></Viewbox>)X";
    s += L"<Canvas IsHitTestVisible=\"False\" Name=\"" + p + L"GridV\"><Path Stroke=\"#2C2C2C\" StrokeThickness=\"1\" Data=\"";
    for (int x=19;x<=2*kTile+kColumnGap+20;x+=19)
        s += L"M"+std::to_wstring(x)+L".5,0 V400 ";
    s += L"\" /></Canvas>";
    s += LR"X(<Canvas Name=")X"; s += p;
    s += LR"X(Graph" IsHitTestVisible="False"><Polygon Name=")X"; s += p;
    s += LR"X(Fill" Fill=")X"; s += fill;
    s += LR"X(" Points="0,152 0,150 152,150 152,152" /><Polyline Name=")X"; s += p;
    s += LR"X(Line" Stroke=")X"; s += line;
    s += LR"X(" StrokeThickness="1.5" StrokeLineJoin="Round" Points="0,150 152,150" />)X";
    if (send) {
        s += LR"X(<Polyline Name=")X"; s += p;
        s += LR"X(SendLine" Stroke=")X"; s += line;
        s += LR"X(" StrokeThickness="1.5" StrokeDashArray="2,2" StrokeLineJoin="Round" Points="0,151 152,151" />)X";
    }
    s += LR"X(</Canvas><Grid VerticalAlignment="Top" Margin="8,6,8,0" IsHitTestVisible="False"><Grid.ColumnDefinitions><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions><StackPanel Grid.Column="0" HorizontalAlignment="Left" VerticalAlignment="Top">)X";
    s += line1;
    s += line2;
    s += LR"X(</StackPanel><TextBlock Grid.Column="1" Name=")X"; s += p;
    s += LR"X(Title" Text=")X"; s += title;
    s += LR"X(" FontSize="22" FontWeight="Normal" Foreground="White" HorizontalAlignment="Right" VerticalAlignment="Top" Margin="8,0,0,0" /></Grid></Grid>)X";
    return s;
}

// ---------- Shared helpers for Stopwatch / Timer ----------
template <class T>
static T Get(FrameworkElement const& r, const wchar_t* n) { return r.FindName(n).try_as<T>(); }

static void Show(UIElement const& e, bool on) {
    e.Visibility(on ? Visibility::Visible : Visibility::Collapsed);
}

static std::wstring Btn(const wchar_t* name, const wchar_t* text, const wchar_t* bg, int col = -1) {
    std::wstring s = L"<Button Name=\""; s += name;
    s += L"\" Content=\""; s += text;
    s += L"\" Background=\""; s += bg;
    s += L"\" MinWidth=\"0\" MinHeight=\"0\" Height=\"28\" Padding=\"0\" CornerRadius=\"4\" BorderThickness=\"0\" FontSize=\"12\" HorizontalAlignment=\"Stretch\" VerticalAlignment=\"Bottom\"";
    if (col >= 0) s += L" Grid.Column=\"" + std::to_wstring(col) + L"\"";
    s += L" />";
    return s;
}

static std::wstring BtnPair(const wchar_t* name, const std::wstring& a, const std::wstring& b) {
    std::wstring s = L"<Grid Name=\""; s += name;
    s += LR"X(" VerticalAlignment="Bottom" ColumnSpacing="6" Visibility="Collapsed"><Grid.ColumnDefinitions><ColumnDefinition Width="*"/><ColumnDefinition Width="*"/></Grid.ColumnDefinitions>)X";
    s += a; s += b; s += L"</Grid>";
    return s;
}

static std::wstring Header(const wchar_t* title) {
    std::wstring s = LR"X(<TextBlock Text=")X";
    s += title;
    s += LR"X(" FontSize="13" FontWeight="SemiBold" VerticalAlignment="Top" />)X";
    return s;
}

static const wchar_t* kTileOpen = LR"X(<Border CornerRadius="8" Background="#20888888" BorderBrush="#10000000" BorderThickness="1" Padding="10"><Grid>)X";
static const wchar_t* kNeutral = L"#33FFFFFF";

// ---------- Stopwatch ----------
static std::wstring StopwatchWidget() {
    std::wstring s = kTileOpen;
    s += Header(L"Stopwatch"); 
    s += LR"X(<TextBlock Name="SwTime" Text="00:00.00" FontSize="30" FontWeight="SemiBold" HorizontalAlignment="Center" VerticalAlignment="Center" Margin="0,-6,0,0" />)X";
    s += LR"X(<TextBlock Name="SwLapText" Visibility="Collapsed" FontSize="11" Opacity="0.7" HorizontalAlignment="Center" VerticalAlignment="Bottom" Margin="0,0,0,40" />)X";
    s += Btn(L"SwStart", L"START", kNeutral);
    s += BtnPair(L"SwRun",    Btn(L"SwLap",   L"Lap",    kNeutral, 0),  Btn(L"SwPause",  L"Pause",  kNeutral, 1));
    s += BtnPair(L"SwPaused", Btn(L"SwReset", L"Reset",  L"#B3A53838", 0), Btn(L"SwResume", L"Resume", L"#B3358A3A", 1));
    s += L"</Grid></Border>";
    return s;
}

struct SwState { int mode = 0; ULONGLONG t0 = 0, acc = 0, lapMark = 0; int laps = 0; };  // mode: 0 idle, 1 running, 2 paused

static std::wstring FmtSw(ULONGLONG ms) {
    wchar_t b[32];
    unsigned long long cs = (ms / 10) % 100, s = (ms / 1000) % 60, m = (ms / 60000) % 60, h = ms / 3600000;
    if (h) swprintf_s(b, L"%llu:%02llu:%02llu", h, m, s);
    else   swprintf_s(b, L"%02llu:%02llu.%02llu", m, s, cs);
    return b;
}

static void WireStopwatch(FrameworkElement const& r) {
    auto time = Get<TextBlock>(r, L"SwTime");
    auto lapTxt = Get<TextBlock>(r, L"SwLapText");
    auto bStart = Get<Button>(r, L"SwStart");
    auto gRun = Get<UIElement>(r, L"SwRun");
    auto gPaused = Get<UIElement>(r, L"SwPaused");
    auto bLap = Get<Button>(r, L"SwLap");
    auto bPause = Get<Button>(r, L"SwPause");
    auto bReset = Get<Button>(r, L"SwReset");
    auto bResume = Get<Button>(r, L"SwResume");
    if (!time || !lapTxt || !bStart || !gRun || !gPaused || !bLap || !bPause || !bReset || !bResume) return;

    auto st = std::make_shared<SwState>();
    DispatcherTimer tick;
    tick.Interval(std::chrono::milliseconds(33));

    auto elapsed = [st] { return st->acc + (st->mode == 1 ? GetTickCount64() - st->t0 : 0); };
    auto layout = [=] {
        Show(bStart, st->mode == 0);
        Show(gRun, st->mode == 1);
        Show(gPaused, st->mode == 2);
    };
    tick.Tick([=](auto&&, auto&&) { time.Text(FmtSw(elapsed())); });

    bStart.Click([=](auto&&, auto&&) {
        st->mode = 1; st->t0 = GetTickCount64(); st->acc = 0;
        tick.Start(); layout();
    });
    bPause.Click([=](auto&&, auto&&) {
        st->acc = elapsed(); st->mode = 2;
        tick.Stop(); time.Text(FmtSw(st->acc)); layout();
    });
    bResume.Click([=](auto&&, auto&&) {
        st->mode = 1; st->t0 = GetTickCount64();
        tick.Start(); layout();
    });
    bLap.Click([=](auto&&, auto&&) {
        ULONGLONG e = elapsed();
        st->laps++;
        std::wstring t = L"Lap " + std::to_wstring(st->laps) + L"  " + FmtSw(e - st->lapMark);
        st->lapMark = e;
        lapTxt.Text(t);
        Show(lapTxt, true);
    });
    bReset.Click([=](auto&&, auto&&) {
        *st = SwState{};
        tick.Stop();
        time.Text(L"00:00.00");
        lapTxt.Text(L"");
        Show(lapTxt, false);
        layout();
    });
    layout();
}

// ---------- Timer ----------
static std::wstring TimerWidget() {
    std::wstring s = kTileOpen;
    s += Header(L"Timer"); 
    // setup page
    s += LR"X(<StackPanel Name="TmSetup" VerticalAlignment="Center" Margin="0,22,0,34" Spacing="6">)X";
    s += LR"X(<Grid Height="30"><Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions>)X";
    s += LR"X(<TextBox Name="TmMinutes" Text="15" Width="60" Height="30" MinHeight="0" Padding="4,3,4,3" FontSize="15" TextAlignment="Center" MaxLength="3" InputScope="Number" />)X";
    s += LR"X(<TextBlock Grid.Column="1" Text="min" FontSize="13" Opacity="0.8" VerticalAlignment="Center" Margin="8,0,0,0" />)X";
    s += LR"X(<StackPanel Grid.Column="2" VerticalAlignment="Center"><Button Name="TmUp" Width="26" Height="14" MinWidth="0" MinHeight="0" Padding="0" BorderThickness="0" Background="Transparent" FontFamily="Segoe Fluent Icons" FontSize="8" Content="&#xE70E;" /><Button Name="TmDown" Width="26" Height="14" MinWidth="0" MinHeight="0" Padding="0" BorderThickness="0" Background="Transparent" FontFamily="Segoe Fluent Icons" FontSize="8" Content="&#xE70D;" /></StackPanel></Grid>)X";
    s += LR"X(<StackPanel Orientation="Horizontal" Spacing="6" HorizontalAlignment="Center"><Button Name="TmP5" Content="+5m" Width="54" Height="24" MinWidth="0" MinHeight="0" Padding="0" FontSize="11" CornerRadius="12" BorderThickness="0" Background="#33FFFFFF" /><Button Name="TmP10" Content="+10m" Width="54" Height="24" MinWidth="0" MinHeight="0" Padding="0" FontSize="11" CornerRadius="12" BorderThickness="0" Background="#33FFFFFF" /></StackPanel></StackPanel>)X";
    // running page (same size/position as the clock's time)
    s += LR"X(<TextBlock Name="TmTime" Text="15:00" Visibility="Collapsed" FontSize="40" FontWeight="SemiBold" HorizontalAlignment="Center" VerticalAlignment="Center" />)X";
    s += LR"X(<TextBlock Name="TmNote" Text="Time's up" Visibility="Collapsed" FontSize="12" Opacity="0.7" HorizontalAlignment="Center" VerticalAlignment="Bottom" Margin="0,0,0,34" />)X";
    s += Btn(L"TmStart", L"START", kNeutral);
    s += BtnPair(L"TmRun", Btn(L"TmStop", L"Stop", L"#B3A53838", 0), Btn(L"TmPlus", L"+1 min", kNeutral, 1));
    s += L"</Grid></Border>";
    return s;
}

struct TmState { int mode = 0; ULONGLONG end = 0; int flashN = 0; };   // mode: 0 setup, 1 running, 2 finished

static int ReadMins(TextBox const& tb) {
    int v = _wtoi(tb.Text().c_str());
    return v < 1 ? 1 : (v > 999 ? 999 : v);
}
static void SetMins(TextBox const& tb, int v) {
    tb.Text(std::to_wstring(v < 1 ? 1 : (v > 999 ? 999 : v)));
}

static void PlayAlarm() {
    wchar_t path[MAX_PATH];
    GetWindowsDirectoryW(path, MAX_PATH);
    wcscat_s(path, L"\\Media\\Alarm01.wav");
    // PlaySound goes to the default audio device chosen in Windows
    if (!PlaySoundW(path, nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT))
        MessageBeep(MB_ICONEXCLAMATION);
}
static void StopAlarm() { PlaySoundW(nullptr, nullptr, 0); }

static void NotifyTimerDone() {
    try {
        using namespace winrt::Windows::UI::Notifications;
        using namespace winrt::Windows::Data::Xml::Dom;
        XmlDocument doc;
        doc.LoadXml(L"<toast><visual><binding template=\"ToastGeneric\"><text>Timer</text><text>Time's up</text></binding></visual><audio silent=\"true\"/></toast>");
        ToastNotification toast(doc);
        auto n = ToastNotificationManager::CreateToastNotifier();
        if (n.Setting() != NotificationSetting::Enabled) {
            // Start menu host has no notification entry: borrow one that can show toasts
            n = ToastNotificationManager::CreateToastNotifier(
                L"{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}\\WindowsPowerShell\\v1.0\\powershell.exe");
        }
        n.Show(toast);
    } catch (...) {}
}

static void WireTimer(FrameworkElement const& r) {
    auto border = r.try_as<Border>();
    auto mins = Get<TextBox>(r, L"TmMinutes");
    auto setup = Get<UIElement>(r, L"TmSetup");
    auto time = Get<TextBlock>(r, L"TmTime");
    auto note = Get<UIElement>(r, L"TmNote");
    auto bStart = Get<Button>(r, L"TmStart");
    auto gRun = Get<UIElement>(r, L"TmRun");
    auto bStop = Get<Button>(r, L"TmStop");
    auto bPlus = Get<Button>(r, L"TmPlus");
    auto bUp = Get<Button>(r, L"TmUp");
    auto bDown = Get<Button>(r, L"TmDown");
    auto bP5 = Get<Button>(r, L"TmP5");
    auto bP10 = Get<Button>(r, L"TmP10");
    if (!border || !mins || !setup || !time || !note || !bStart || !gRun || !bStop || !bPlus || !bUp || !bDown || !bP5 || !bP10) return;

    auto st = std::make_shared<TmState>();
    DispatcherTimer tick;
    tick.Interval(std::chrono::milliseconds(200));

    // background flash (orange <-> normal), stops after ~15 s or when dismissed
    DispatcherTimer flash;
    flash.Interval(std::chrono::milliseconds(450));
    auto origBrush = border.Background();
    Media::SolidColorBrush flashBrush(winrt::Windows::UI::Color{0xB0, 0xE0, 0x5A, 0x1E});
    flash.Tick([=](auto&&, auto&&) {
        st->flashN++;
        if (st->flashN > 33) { flash.Stop(); border.Background(origBrush); return; }
        if (st->flashN % 2) border.Background(flashBrush);
        else border.Background(origBrush);
    });
    auto stopFlash = [=] {
        flash.Stop();
        st->flashN = 0;
        border.Background(origBrush);
        StopAlarm();
    };

    auto layout = [=] {
        Show(setup, st->mode == 0);
        Show(bStart, st->mode == 0);
        Show(time, st->mode != 0);
        Show(gRun, st->mode != 0);
        Show(note, st->mode == 2);
    };
    auto render = [=] {
        ULONGLONG now = GetTickCount64();
        ULONGLONG rem = st->end > now ? st->end - now : 0;
        ULONGLONG sec = (rem + 999) / 1000;
        wchar_t b[32];
        if (sec >= 3600) {
            swprintf_s(b, L"%llu:%02llu:%02llu", sec / 3600, (sec / 60) % 60, sec % 60);
            time.FontSize(28);
        } else {
            swprintf_s(b, L"%02llu:%02llu", sec / 60, sec % 60);
            time.FontSize(40);
        }
        time.Text(b);
        if (rem == 0 && st->mode == 1) {
            st->mode = 2;
            tick.Stop();
            PlayAlarm();
            NotifyTimerDone();
            st->flashN = 0;
            flash.Start();
            layout();
        }
    };
    tick.Tick([=](auto&&, auto&&) { render(); });

    bUp.Click([=](auto&&, auto&&) { SetMins(mins, ReadMins(mins) + 1); });
    bDown.Click([=](auto&&, auto&&) { SetMins(mins, ReadMins(mins) - 1); });
    bP5.Click([=](auto&&, auto&&) { SetMins(mins, ReadMins(mins) + 5); });
    bP10.Click([=](auto&&, auto&&) { SetMins(mins, ReadMins(mins) + 10); });

    bStart.Click([=](auto&&, auto&&) {
        int m = ReadMins(mins);
        SetMins(mins, m);
        st->end = GetTickCount64() + (ULONGLONG)m * 60000;
        st->mode = 1;
        render(); layout(); tick.Start();
    });
    bPlus.Click([=](auto&&, auto&&) {
        stopFlash();
        ULONGLONG now = GetTickCount64();
        if (st->mode == 2) st->end = now + 60000;
        else st->end += 60000;
        st->mode = 1;
        render(); layout(); tick.Start();
    });
    bStop.Click([=](auto&&, auto&&) {
        stopFlash();
        st->mode = 0;
        tick.Stop();
        layout();
    });
    layout();
}

// ---------- Widgets ----------
static std::wstring ProfileWidget() {
    return LR"X(<HyperlinkButton NavigateUri="ms-settings:" Padding="0" CornerRadius="8" HorizontalAlignment="Stretch" VerticalAlignment="Stretch" HorizontalContentAlignment="Stretch" VerticalContentAlignment="Stretch"><Border Name="ProfBorder" CornerRadius="8"><Border.Background><ImageBrush Stretch="UniformToFill" /></Border.Background><Grid VerticalAlignment="Bottom" Height="44" CornerRadius="0,0,8,8"><Grid.Background><LinearGradientBrush StartPoint="0,0" EndPoint="0,1"><GradientStop Color="#00000000" Offset="0"/><GradientStop Color="#B3000000" Offset="1"/></LinearGradientBrush></Grid.Background><TextBlock Name="ProfName" Text="" Foreground="White" FontSize="13" FontWeight="SemiBold" TextTrimming="CharacterEllipsis" HorizontalAlignment="Left" VerticalAlignment="Bottom" Margin="10,0,10,8" /></Grid></Border></HyperlinkButton>)X";
}

static const wchar_t* AlbumBackdrop() { return LR"X(<Border Name="MusicBg" CornerRadius="8" Background="#2B2B2B" /><Border CornerRadius="8" Opacity="0.6" IsHitTestVisible="False"><Border.Background><AcrylicBrush BackgroundSource="Backdrop" TintColor="#00000000" TintOpacity="0" TintLuminosityOpacity="0" FallbackColor="#00000000" /></Border.Background></Border><Border Name="MusicBgTint" CornerRadius="8" Background="Transparent" IsHitTestVisible="False" />)X"; }

static std::wstring BuildMusicWidget(int width, int height) {
    const bool compact = width == 1 && height == 1;
    const bool portrait = width == 1 && height > 1;
    const bool lyrics = width > 1 && height > 1;
    std::wstring x = compact ? L"<Grid Background=\"Transparent\">" : L"<Grid>";
    x += AlbumBackdrop();
    if (lyrics)
        x += LR"X(<Grid><Grid.RowDefinitions><RowDefinition Height="152"/><RowDefinition Height="*"/></Grid.RowDefinitions>)X";
    if (portrait)
        x += LR"X(<Grid><Grid.RowDefinitions><RowDefinition Height="152"/><RowDefinition Height="*"/></Grid.RowDefinitions>)X";
    else if (!compact)
        x += LR"X(<Grid><Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/></Grid.ColumnDefinitions>)X";
    x += LR"X(<Border Name="MusicArt" Width="120" Height="120" Margin="16" CornerRadius="6" Background="#4C4A48" VerticalAlignment="Center"><TextBlock Name="MusicArtGlyph" Text="&#xE8D6;" FontFamily="Segoe Fluent Icons" FontSize="40" Foreground="White" Opacity="0.6" HorizontalAlignment="Center" VerticalAlignment="Center" /></Border>)X";
    if (compact)
        x += LR"X(<Grid Name="MusicControls" Visibility="Collapsed"><StackPanel VerticalAlignment="Center" Margin="16,0">)X";
    else if (portrait)
        x += LR"X(<StackPanel Grid.Row="1" VerticalAlignment="Center" Margin="16,0">)X";
    else
        x += LR"X(<StackPanel Grid.Column="1" VerticalAlignment="Center" Margin="0,0,16,0">)X";
    x += LR"X(<TextBlock Name="MusicAppName" Text="Music" Foreground="White" Opacity="0.7" FontSize="11" /><TextBlock Name="MusicTitle" Text="Nothing playing" Foreground="White" FontSize="15" FontWeight="SemiBold" TextTrimming="CharacterEllipsis" /><TextBlock Name="MusicArtist" Text="" Foreground="White" Opacity="0.7" FontSize="12" TextTrimming="CharacterEllipsis" /><Grid Name="MusicSeekHost" Height="16" Margin="0,4,0,4" Background="Transparent"><Border Name="MusicSeekTrack" Height="4" CornerRadius="2" Background="#33FFFFFF" VerticalAlignment="Center" /><Border Name="MusicSeekFill" Height="4" Width="0" CornerRadius="2" HorizontalAlignment="Left" VerticalAlignment="Center" Background="{ThemeResource SystemControlHighlightAccentBrush}" /><Ellipse Name="MusicSeekThumb" Width="14" Height="14" HorizontalAlignment="Left" VerticalAlignment="Center" Visibility="Collapsed" IsHitTestVisible="False" Fill="{ThemeResource SystemControlHighlightAccentBrush}" Stroke="White" StrokeThickness="2" /></Grid>)X";
    x += LR"X(<StackPanel Orientation="Horizontal" Spacing="8"><Button Name="MusicPrev" Width="32" Height="32" Padding="0" CornerRadius="16" Background="Transparent" BorderThickness="0" Foreground="White" FontFamily="Segoe Fluent Icons" FontSize="14" Content="&#xE100;" /><Button Name="MusicPlay" Width="32" Height="32" Padding="0" CornerRadius="16" BorderThickness="0" Foreground="White" Background="{ThemeResource SystemControlHighlightAccentBrush}" FontFamily="Segoe Fluent Icons" FontSize="14" Content="&#xE768;" /><Button Name="MusicNext" Width="32" Height="32" Padding="0" CornerRadius="16" Background="Transparent" BorderThickness="0" Foreground="White" FontFamily="Segoe Fluent Icons" FontSize="14" Content="&#xE101;" /></StackPanel>)X";
    x += L"</StackPanel></Grid>";
    if (lyrics)
        x += LR"X(<Canvas Grid.Row="1" Name="LyricLines" Margin="12,4,12,12" IsHitTestVisible="False"/></Grid>)X";
    x += L"</Grid>";
    return x;
}

static std::wstring MusicWidget() {
    return BuildMusicWidget(2, 1);
}

static std::wstring WeatherWidget() {
    return LR"X(<Grid><Border Name="WeatherBg" CornerRadius="8"><Border.Background><ImageBrush ImageSource="https://images.unsplash.com/photo-1754764979352-ed7ce14dc545?fm=jpg&amp;q=60&amp;w=400&amp;auto=format&amp;fit=crop" Stretch="UniformToFill" /></Border.Background></Border><Border CornerRadius="8" Opacity="0.5" IsHitTestVisible="False"><Border.Background><AcrylicBrush BackgroundSource="Backdrop" TintColor="#00000000" TintOpacity="0" TintLuminosityOpacity="0" FallbackColor="#00000000" /></Border.Background></Border><Border CornerRadius="8" IsHitTestVisible="False"><Border.Background><LinearGradientBrush StartPoint="0,0" EndPoint="0,1"><GradientStop Color="#1A000000" Offset="0"/><GradientStop Color="#66000000" Offset="1"/></LinearGradientBrush></Border.Background></Border><StackPanel VerticalAlignment="Center" Margin="14,0,10,0"><Grid><Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/></Grid.ColumnDefinitions><Image Name="WeatherIcon" Source="https://cdn.jsdelivr.net/gh/microsoft/fluentui-emoji@latest/assets/Sun%20behind%20cloud/3D/sun_behind_cloud_3d.png" Width="40" Height="40" VerticalAlignment="Center" Margin="0,0,6,0" /><StackPanel Grid.Column="1" VerticalAlignment="Center"><TextBlock Name="WeatherTemp" Text="28°C" Foreground="White" FontSize="24" FontWeight="SemiBold" /><TextBlock Name="WeatherCondition" Text="Partly cloudy" Foreground="White" Opacity="0.6" FontSize="11" Margin="0,-2,0,0" TextTrimming="CharacterEllipsis" /></StackPanel></Grid><TextBlock Name="WeatherAqi" Text="AQI 52 (Good)" Foreground="White" FontSize="12" Margin="0,8,0,0" /><TextBlock Name="WeatherCity" Text="Hyderabad" Foreground="White" Opacity="0.85" FontSize="12" Margin="0,2,0,0" /></StackPanel></Grid>)X";
}

static std::wstring NetWidget() {
    return StatTile(L"Net", L"NET", L"#40E6004D", L"#F5628E", true,
        Info(L"&#xE74A;", L"NetUpValue", L"&#58; 3.1 MB/s", false),
        Info(L"&#xE74B;", L"NetDownValue", L"&#58; 12.4 MB/s", true));
}
static std::wstring RamWidget() {
    return StatTile(L"Ram", L"RAM", L"#380046C8", L"#5C9EFA", false,
        Info(L"&#xEB44;", L"RamPercent", L"48%", false),
        Info(L"&#xEEA0;", L"RamUsage", L"15.2 / 32 GB", true));
}
static std::wstring CpuWidget() {
    return StatTile(L"Cpu", L"CPU", L"#47006E8C", L"#39B8E3", false,
        Info(L"&#xEEA1;", L"CpuPercent", L"8%", false, L"CpuTemp", L"(68°C)"),
        Info(L"&#xE950;", L"CpuFreq", L"4.22 GHz", true));
}
static std::wstring GpuWidget() {
    return StatTile(L"Gpu", L"GPU", L"#599600AA", L"#DE68F2", false,
        Info(L"&#xE81E;", L"GpuPercent", L"2%", false, L"GpuTemp", L"(43°C)"),
        Info(L"&#xEEA0;", L"GpuVram", L"2.4 / 16 GB", true));
}

static std::wstring ClockWidget() {
    return LR"X(<Border CornerRadius="8" Background="#20888888" BorderBrush="#10000000" BorderThickness="1"><StackPanel VerticalAlignment="Center" HorizontalAlignment="Center"><TextBlock Text="Clock" FontSize="14" Opacity="0.85" HorizontalAlignment="Center" /><TextBlock Name="ClockTime" Text="00:00" FontSize="40" FontWeight="SemiBold" HorizontalAlignment="Center" Margin="0,2,0,2" /><TextBlock Name="ClockDate" Text="" FontSize="15" Opacity="0.85" HorizontalAlignment="Center" /></StackPanel></Border>)X";
}

// ----------------------- Account Widget Helper -----------------------

static std::wstring CurrentUserSid() {
    std::wstring out;
    HANDLE tok;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return out;
    DWORD len = 0;
    GetTokenInformation(tok, TokenUser, nullptr, 0, &len);
    std::vector<BYTE> buf(len);
    if (len && GetTokenInformation(tok, TokenUser, buf.data(), len, &len)) {
        LPWSTR s = nullptr;
        if (ConvertSidToStringSidW(((TOKEN_USER*)buf.data())->User.Sid, &s)) {
            out = s;
            LocalFree(s);
        }
    }
    CloseHandle(tok);
    return out;
}

// Windows records the account picture files per user in the registry
static std::wstring AccountPicturePath() {
    std::wstring sid = CurrentUserSid();
    if (sid.empty()) return L"";
    std::wstring key = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AccountPicture\\Users\\" + sid;
    for (auto v : {L"Image448", L"Image424", L"Image240", L"Image208", L"Image1080", L"Image192"}) {
        wchar_t p[MAX_PATH];
        DWORD sz = sizeof(p);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), v, RRF_RT_REG_SZ, nullptr, p, &sz) == ERROR_SUCCESS)
            return p;
    }
    return L"";
}

static std::vector<BYTE> ReadFileBytes(const std::wstring& path) {
    std::vector<BYTE> d;
    if (path.empty()) return d;
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return d;
    LARGE_INTEGER sz;
    if (GetFileSizeEx(h, &sz) && sz.QuadPart > 0 && sz.QuadPart < 32 * 1024 * 1024) {
        d.resize((size_t)sz.QuadPart);
        DWORD rd = 0;
        if (!ReadFile(h, d.data(), (DWORD)d.size(), &rd, nullptr) || rd != d.size()) d.clear();
    }
    CloseHandle(h);
    return d;
}

static std::wstring UserDisplayName() {
    typedef BOOLEAN(WINAPI * GetUserNameExFn)(int, LPWSTR, PULONG);
    if (HMODULE m = LoadLibraryW(L"secur32.dll")) {
        auto f = (GetUserNameExFn)GetProcAddress(m, "GetUserNameExW");
        wchar_t b[256];
        ULONG sz = 256;
        if (f && f(3 /* NameDisplay */, b, &sz) && b[0]) return b;
    }
    wchar_t un[256];
    DWORD n = GetEnvironmentVariableW(L"USERNAME", un, 256);
    return (n && n < 256) ? std::wstring(un) : std::wstring(L"User");
}

static void WireProfile(FrameworkElement const& r) {
    // walk the tree directly instead of FindName
    auto hb = r.try_as<ContentControl>();
    if (!hb) return;
    auto border = hb.Content().try_as<Border>();
    if (!border) return;
    auto grid = border.Child().try_as<Grid>();
    if (!grid) return;
    auto nameTb = grid.Children().GetAt(0).try_as<TextBlock>();
    if (!nameTb) return;

    nameTb.Text(UserDisplayName());

    auto brush = border.Background().try_as<Media::ImageBrush>();
    if (!brush) return;
    auto dispatcher = Window::Current().Dispatcher();

    std::thread([=] {
        try { init_apartment(apartment_type::multi_threaded); } catch (...) {}
        try {
            auto bytes = ReadFileBytes(AccountPicturePath());
            if (bytes.empty()) return;
            winrt::Windows::Storage::Streams::InMemoryRandomAccessStream stream;
            winrt::Windows::Storage::Streams::DataWriter w(stream);
            w.WriteBytes(bytes);
            w.StoreAsync().get();
            w.DetachStream();
            stream.Seek(0);
            dispatcher.RunAsync(CoreDispatcherPriority::Normal, [=] {
                try {
                    Media::Imaging::BitmapImage bmp;
                    bmp.SetSourceAsync(stream);
                    brush.ImageSource(bmp);
                } catch (...) {}
            });
        } catch (...) {}
    }).detach();
}

// ---------- Quick Launch ----------
static const GUID kIidBufferByteAccess = {0x905a0fef, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
struct IBufferByteAccessQL : ::IUnknown {
    virtual HRESULT __stdcall Buffer(uint8_t** value) = 0;
};
static const PROPERTYKEY kPkeyAumid = {{0x9F4C2855, 0x9F79, 0x4B39, {0xA8, 0xD0, 0xE1, 0xD4, 0x2D, 0xE1, 0xD5, 0xF3}}, 5};

static const PROPERTYKEY kPkeyFileDesc = {{0x0CEF7D53, 0xFA64, 0x11D1, {0xA2, 0x03, 0x00, 0x00, 0xF8, 0x1F, 0xED, 0xEE}}, 3};

struct AppInfo { std::wstring key, name, aumid, exe; };   // key: "A|<aumid>" or "E|<exe path>"
struct IconData { int w = 0, h = 0, src = 0; std::vector<BYTE> px; };   // src: 1 = app ID / window icon, 0 = exe fallback

static std::mutex g_qlMu;
static std::vector<std::wstring> g_recent;              // keys, most recent first
static std::map<std::wstring, AppInfo> g_apps;          // key -> info
static std::map<std::wstring, IconData> g_icons;
static std::atomic<bool> g_qlStarted{false}, g_qlStop{false};
static std::thread g_qlThread;
static const size_t kRecentMax = 16;

static std::wstring Lower(std::wstring s) { for (auto& c : s) c = towlower(c); return s; }
static bool IsUwpAumid(const std::wstring& a) { return a.find(L'!') != std::wstring::npos; }

static AppInfo AppFromKey(const std::wstring& key) {
    AppInfo a;
    a.key = key;
    if (key.rfind(L"A|", 0) == 0) a.aumid = key.substr(2);
    else if (key.rfind(L"E|", 0) == 0) a.exe = key.substr(2);
    return a;
}

static void SaveRecentLocked() {
    std::wstring s;
    for (auto& k : g_recent) {
        auto& a = g_apps[k];
        s += k; s += L'\t'; s += a.exe; s += L'\t'; s += a.name; s += L'\n';
    }
    Wh_SetStringValue(L"quickLaunchRecent", s.c_str());
}

static void LoadRecent() {
    std::vector<wchar_t> buf(16384, 0);
    Wh_GetStringValue(L"quickLaunchRecent", buf.data(), buf.size());
    std::wstring s = buf.data();
    std::lock_guard<std::mutex> lk(g_qlMu);
    size_t pos = 0;
    while (pos < s.size()) {
        size_t e = s.find(L'\n', pos);
        if (e == std::wstring::npos) e = s.size();
        std::wstring line = s.substr(pos, e - pos);
        pos = e + 1;
        size_t t1 = line.find(L'\t');
        size_t t2 = t1 == std::wstring::npos ? std::wstring::npos : line.find(L'\t', t1 + 1);
        std::wstring key = line.substr(0, t1);
        if (key.rfind(L"A|", 0) != 0 && key.rfind(L"E|", 0) != 0) continue;
        if (key.rfind(L"E|", 0) == 0 && Lower(key).find(L"\\windowsapps\\") != std::wstring::npos) continue;
        AppInfo a = AppFromKey(key);
        if (t1 != std::wstring::npos && !a.aumid.empty())
            a.exe = line.substr(t1 + 1, t2 == std::wstring::npos ? std::wstring::npos : t2 - t1 - 1);
        if (t2 != std::wstring::npos) a.name = line.substr(t2 + 1);
        if (g_recent.size() < kRecentMax) { g_apps[key] = a; g_recent.push_back(key); }
    }
}

static void RecordUse(const AppInfo& a, bool front) {
    std::lock_guard<std::mutex> lk(g_qlMu);
    auto it = std::find(g_recent.begin(), g_recent.end(), a.key);
    if (!front && it != g_recent.end()) return;
    std::wstring oldName = g_apps[a.key].name;
    g_apps[a.key] = a;
    if (g_apps[a.key].name.empty()) g_apps[a.key].name = oldName;
    if (it != g_recent.end()) g_recent.erase(it);
    if (front) g_recent.insert(g_recent.begin(), a.key);
    else g_recent.push_back(a.key);
    if (g_recent.size() > kRecentMax) g_recent.resize(kRecentMax);
    SaveRecentLocked();
}

// move an existing entry to the front (used when you click it)
static void BumpRecent(const std::wstring& key) {
    std::lock_guard<std::mutex> lk(g_qlMu);
    auto it = std::find(g_recent.begin(), g_recent.end(), key);
    if (it == g_recent.end()) return;
    g_recent.erase(it);
    g_recent.insert(g_recent.begin(), key);
    SaveRecentLocked();
}

static bool IsAppWindow(HWND h) {
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return false;
    if (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return false;
    if (GetWindowTextLengthW(h) == 0) return false;
    BOOL cloaked = FALSE;
    if (SUCCEEDED(DwmGetWindowAttribute(h, 14 /*DWMWA_CLOAKED*/, &cloaked, sizeof(cloaked))) && cloaked) return false;
    wchar_t cls[64];
    if (GetClassNameW(h, cls, 64)) {
        if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcsncmp(cls, L"Shell_", 6)) return false;
    }
    return true;
}

static void WindowIdentity(HWND h, std::wstring& aumid, std::wstring& exe) {
    aumid.clear(); exe.clear();
    com_ptr<IPropertyStore> ps;
    if (SUCCEEDED(SHGetPropertyStoreForWindow(h, IID_PPV_ARGS(ps.put())))) {
        PROPVARIANT pv;
        PropVariantInit(&pv);
        if (SUCCEEDED(ps->GetValue(kPkeyAumid, &pv)) && pv.vt == VT_LPWSTR && pv.pwszVal) aumid = pv.pwszVal;
        PropVariantClear(&pv);
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t b[MAX_PATH * 2];
        DWORD n = ARRAYSIZE(b);
        if (QueryFullProcessImageNameW(p, 0, b, &n)) exe = b;
        // packaged apps (new Notepad, etc.) whose window doesn't expose an app ID
        if (aumid.empty() && Lower(exe).find(L"applicationframehost.exe") == std::wstring::npos) {
            typedef LONG(WINAPI * GetAumidFn)(HANDLE, UINT32*, PWSTR);
            static GetAumidFn fn = (GetAumidFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetApplicationUserModelId");
            if (fn) {
                wchar_t ab[256];
                UINT32 an = 256;
                if (fn(p, &an, ab) == ERROR_SUCCESS) aumid = ab;
            }
        }
        CloseHandle(p);
    }
}

// identify the app a window belongs to; false = ignore this window
static bool KeyForWindow(HWND h, AppInfo& out) {
    std::wstring wa, we;
    WindowIdentity(h, wa, we);
    std::wstring le = Lower(we);
    size_t sl = le.find_last_of(L'\\');
    std::wstring file = sl == std::wstring::npos ? le : le.substr(sl + 1);
    static const wchar_t* skip[] = {L"startmenuexperiencehost.exe", L"searchhost.exe", L"searchapp.exe",
                                    L"textinputhost.exe", L"shellexperiencehost.exe", L"lockapp.exe"};
    for (auto s : skip) if (file == s) return false;

    out = AppInfo{};
    if (!wa.empty()) {
        out.key = L"A|" + wa;
        out.aumid = wa;
        out.exe = IsUwpAumid(wa) ? L"" : we;
        return true;
    }
    if (!we.empty() && file != L"applicationframehost.exe") {
        out.key = L"E|" + we;
        out.exe = we;
        return true;
    }
    return false;
}

static bool AppMatches(const AppInfo& a, const std::wstring& wa, const std::wstring& we) {
    if (!a.aumid.empty() && !wa.empty() && Lower(a.aumid) == Lower(wa)) return true;
    if (!a.exe.empty() && !we.empty() && Lower(a.exe) == Lower(we)) return true;
    return false;
}

static bool GrabIcon(IShellItemImageFactory* f, IconData& out) {
    if (!f) return false;
    HBITMAP hb = nullptr;
    if (FAILED(f->GetImage(SIZE{64, 64}, SIIGBF_ICONONLY, &hb)) || !hb) return false;
    BITMAP bm{};
    GetObjectW(hb, sizeof(bm), &bm);
    int w = bm.bmWidth, h = bm.bmHeight;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    out.w = w; out.h = h;
    out.px.assign((size_t)w * h * 4, 0);
    HDC dc = GetDC(nullptr);
    int ok = GetDIBits(dc, hb, 0, h, out.px.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    DeleteObject(hb);
    if (!ok) return false;
    bool anyAlpha = false;
    for (size_t i = 3; i < out.px.size(); i += 4) if (out.px[i]) { anyAlpha = true; break; }
    if (!anyAlpha) for (size_t i = 3; i < out.px.size(); i += 4) out.px[i] = 255;
    return true;
}

static HICON WindowHicon(HWND h) {
    DWORD_PTR r = 0;
    if (SendMessageTimeoutW(h, WM_GETICON, ICON_BIG, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 150, &r) && r) return (HICON)r;
    r = 0;
    if (SendMessageTimeoutW(h, WM_GETICON, ICON_SMALL2, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 150, &r) && r) return (HICON)r;
    if (HICON i = (HICON)GetClassLongPtrW(h, GCLP_HICON)) return i;
    return (HICON)GetClassLongPtrW(h, GCLP_HICONSM);
}

// the icon the taskbar button shows for this window
static bool GrabWindowIcon(HWND h, IconData& out) {
    HICON ic = WindowHicon(h);
    if (!ic) return false;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = 64;
    bi.bmiHeader.biHeight = -64;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(dc);
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bool ok = false;
    if (dib && bits) {
        HGDIOBJ old = SelectObject(mem, dib);
        memset(bits, 0, 64 * 64 * 4);
        DrawIconEx(mem, 0, 0, ic, 64, 64, 0, nullptr, DI_NORMAL);
        GdiFlush();
        out.w = out.h = 64;
        out.px.assign((BYTE*)bits, (BYTE*)bits + 64 * 64 * 4);
        SelectObject(mem, old);
        bool anyAlpha = false;
        for (size_t i = 3; i < out.px.size(); i += 4) if (out.px[i]) { anyAlpha = true; break; }
        if (!anyAlpha)   // old-style icon without an alpha channel
            for (size_t i = 0; i < out.px.size(); i += 4)
                if (out.px[i] | out.px[i + 1] | out.px[i + 2]) out.px[i + 3] = 255;
        ok = true;
    }
    if (dib) DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, dc);
    return ok;
}

static std::wstring IconValueName(const std::wstring& key) {
    wchar_t b[48];
    swprintf_s(b, L"qlicon_%llx", (unsigned long long)std::hash<std::wstring>{}(key));
    return b;
}

static void SaveIcon(const std::wstring& key, const IconData& ic) {
    if (ic.w <= 0 || ic.w > 64 || ic.h <= 0 || ic.h > 64 || ic.px.size() != (size_t)ic.w * ic.h * 4) return;
    std::vector<BYTE> buf(12 + ic.px.size());
    int hdr[3] = {ic.w, ic.h, ic.src};
    memcpy(buf.data(), hdr, 12);
    memcpy(buf.data() + 12, ic.px.data(), ic.px.size());
    Wh_SetBinaryValue(IconValueName(key).c_str(), buf.data(), buf.size());
}

static bool LoadSavedIcon(const std::wstring& key, IconData& ic) {
    std::vector<BYTE> buf(12 + 64 * 64 * 4);
    size_t n = Wh_GetBinaryValue(IconValueName(key).c_str(), buf.data(), buf.size());
    if (n < 12) return false;
    int hdr[3];
    memcpy(hdr, buf.data(), 12);
    if (hdr[0] <= 0 || hdr[0] > 64 || hdr[1] <= 0 || hdr[1] > 64 || n != 12 + (size_t)hdr[0] * hdr[1] * 4) return false;
    ic.w = hdr[0]; ic.h = hdr[1]; ic.src = hdr[2];
    ic.px.assign(buf.begin() + 12, buf.begin() + n);
    return true;
}

// icon + name: app ID first, then the window's own icon, then the exe
static void LoadAppIcon(const AppInfo& a, HWND hwnd, IconData& ic, std::wstring& name) {
    auto fromItem = [&](const std::wstring& path, bool wantIcon, bool useDesc) -> bool {
        com_ptr<IShellItem2> item;
        if (FAILED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(item.put())))) return false;
        PWSTR p = nullptr;
        if (name.empty()) {
            if (useDesc) {
                if (SUCCEEDED(item->GetString(kPkeyFileDesc, &p)) && p) { name = p; CoTaskMemFree(p); }
            } else if (SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &p)) && p) { name = p; CoTaskMemFree(p); }
        }
        if (!wantIcon) return true;
        ic = IconData{};
        auto f = item.try_as<IShellItemImageFactory>();
        return f && GrabIcon(f.get(), ic);
    };

    bool got = false;
    if (!a.aumid.empty()) {
        got = fromItem(L"shell:AppsFolder\\" + a.aumid, true, false);
        if (got) ic.src = 1;
    }
    if (!got && hwnd) {
        ic = IconData{};
        got = GrabWindowIcon(hwnd, ic);
        if (got) ic.src = 1;
    }
    if (!got && !a.exe.empty()) {
        got = fromItem(a.exe, true, true);
        if (got) ic.src = 0;
    }
    if (!got) ic = IconData{};
    if (name.empty() && !a.exe.empty()) fromItem(a.exe, false, true);
    if (name.empty()) {
        std::wstring path = !a.exe.empty() ? a.exe : a.aumid;
        size_t sl = path.find_last_of(L'\\');
        name = sl == std::wstring::npos ? path : path.substr(sl + 1);
        if (name.size() > 4 && Lower(name.substr(name.size() - 4)) == L".exe") name.resize(name.size() - 4);
    }
}

struct QlHit { DWORD pid; AppInfo app; HWND hwnd; };

static BOOL CALLBACK QlScanProc(HWND h, LPARAM lp) {
    auto* v = (std::vector<QlHit>*)lp;
    if (!IsAppWindow(h)) return TRUE;
    AppInfo a;
    if (!KeyForWindow(h, a)) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    v->push_back(QlHit{pid, a, h});
    return TRUE;
}

struct QlFindCtx { const AppInfo* app; HWND found; };

static BOOL CALLBACK QlFindProc(HWND h, LPARAM lp) {
    auto* c = (QlFindCtx*)lp;
    if (!IsAppWindow(h)) return TRUE;
    std::wstring wa, we;
    WindowIdentity(h, wa, we);
    if (AppMatches(*c->app, wa, we)) { c->found = h; return FALSE; }
    return TRUE;
}

static void QlTracker() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    LoadRecent();
    {
        std::vector<std::wstring> keys;
        { std::lock_guard<std::mutex> lk(g_qlMu); keys = g_recent; }
        for (auto& k : keys) {
            IconData ic;
            if (LoadSavedIcon(k, ic)) { std::lock_guard<std::mutex> lk(g_qlMu); g_icons[k] = std::move(ic); }
        }
    }

    std::set<std::pair<DWORD, std::wstring>> known;
    bool first = true;

    while (!g_qlStop) {
        std::vector<QlHit> hits;
        EnumWindows(QlScanProc, (LPARAM)&hits);

        std::set<std::pair<DWORD, std::wstring>> cur;
        std::vector<QlHit> fresh;         // z-order, topmost first
        for (auto& h : hits) {
            auto key = std::make_pair(h.pid, h.app.key);
            if (cur.insert(key).second && !known.count(key)) fresh.push_back(h);
        }
        if (first) {
            for (auto& h : fresh) RecordUse(h.app, false);          // seed with what's already open
        } else {
            for (auto it = fresh.rbegin(); it != fresh.rend(); ++it) RecordUse(it->app, true);
        }
        known = cur;
        first = false;

        // capture the real taskbar icon while the window is open
        for (auto& h : fresh) {
            IconData ic;
            std::wstring name;
            LoadAppIcon(h.app, h.hwnd, ic, name);
            std::lock_guard<std::mutex> lk(g_qlMu);
            if (std::find(g_recent.begin(), g_recent.end(), h.app.key) == g_recent.end()) continue;
            if (ic.w > 0) {
                auto it = g_icons.find(h.app.key);
                if (it == g_icons.end() || it->second.w == 0 || it->second.src <= ic.src) {
                    g_icons[h.app.key] = ic;
                    SaveIcon(h.app.key, ic);
                }
            }
            auto ap = g_apps.find(h.app.key);
            if (ap != g_apps.end() && !name.empty() && ap->second.name != name) {
                ap->second.name = name;
                SaveRecentLocked();
            }
        }

        // remembered apps that still have no icon (not open right now)
        std::vector<std::wstring> want;
        { std::lock_guard<std::mutex> lk(g_qlMu); want = g_recent; }
        for (auto& key : want) {
            AppInfo a;
            {
                std::lock_guard<std::mutex> lk(g_qlMu);
                if (g_icons.count(key)) continue;
                a = g_apps[key];
            }
            IconData ic;
            std::wstring name = a.name;
            LoadAppIcon(a, nullptr, ic, name);
            std::lock_guard<std::mutex> lk(g_qlMu);
            if (!name.empty() && g_apps[key].name != name) { g_apps[key].name = name; SaveRecentLocked(); }
            if (ic.w > 0) SaveIcon(key, ic);
            g_icons[key] = std::move(ic);            // w == 0 means "no icon", not retried
        }

        for (int i = 0; i < 15 && !g_qlStop; i++) Sleep(100);
    }
    CoUninitialize();
}

// focus the app's window if it's open
static void ForceForeground(HWND h) {
    if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
    HWND fg = GetForegroundWindow();
    DWORD ft = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    DWORD me = GetCurrentThreadId();
    bool attached = ft && ft != me && AttachThreadInput(me, ft, TRUE);
    BringWindowToTop(h);
    SetForegroundWindow(h);
    if (attached) AttachThreadInput(me, ft, FALSE);
    if (GetForegroundWindow() != h) {
        // last resort: a synthetic Alt tap makes Windows allow the focus change
        keybd_event(VK_MENU, 0, 0, 0);
        keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
        SetForegroundWindow(h);
    }
}

// focus the app's window if it's open; otherwise launch it and focus it once its window appears
static void ActivateApp(std::wstring key) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    AppInfo app;
    {
        std::lock_guard<std::mutex> lk(g_qlMu);
        auto it = g_apps.find(key);
        if (it == g_apps.end()) { CoUninitialize(); return; }
        app = it->second;
    }

    QlFindCtx ctx{&app, nullptr};
    EnumWindows(QlFindProc, (LPARAM)&ctx);
    if (ctx.found) {
        ForceForeground(ctx.found);
        CoUninitialize();
        return;
    }

    if (IsUwpAumid(app.aumid) || app.exe.empty()) {
        std::wstring target = L"shell:AppsFolder\\" + app.aumid;
        ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    } else {
        ShellExecuteW(nullptr, L"open", app.exe.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    // wait for the new window, then focus it
    for (int i = 0; i < 50 && !g_qlStop; i++) {
        Sleep(200);
        ctx.found = nullptr;
        EnumWindows(QlFindProc, (LPARAM)&ctx);
        if (ctx.found) {
            Sleep(150);                 // let the app finish showing itself
            ForceForeground(ctx.found);
            break;
        }
    }
    CoUninitialize();
}

static std::wstring QuickLaunchWidget() {
    return LR"X(<Border CornerRadius="8" Background="#20888888" BorderBrush="#10000000" BorderThickness="1" Padding="10"><Grid><TextBlock Text="Quick Launch" FontSize="13" FontWeight="SemiBold" VerticalAlignment="Top" /><Grid Name="QlGrid" Margin="0,26,0,0" /><TextBlock Name="QlEmpty" Text="Apps you open appear here" FontSize="11" Opacity="0.6" TextWrapping="Wrap" TextAlignment="Center" HorizontalAlignment="Center" VerticalAlignment="Center" Margin="0,14,0,0" /></Grid></Border>)X";
}

static void WireQuickLaunch(FrameworkElement const& r) {
    auto grid = Get<Grid>(r, L"QlGrid");
    auto empty = Get<UIElement>(r, L"QlEmpty");
    if (!grid || !empty) return;
    if (!g_qlStarted.exchange(true)) g_qlThread = std::thread(QlTracker);

    // 4 icons per 1x1; scales with the tile's span: 8 for 2x1 / 1x2, 16 for 2x2
    int cols = 2 * Grid::GetColumnSpan(r), rows = 2 * Grid::GetRowSpan(r);
    int total = cols * rows;
    for (int i = 0; i < cols; i++) {
        ColumnDefinition d; d.Width(GridLength{1, GridUnitType::Star});
        grid.ColumnDefinitions().Append(d);
    }
    for (int i = 0; i < rows; i++) {
        RowDefinition d; d.Height(GridLength{1, GridUnitType::Star});
        grid.RowDefinitions().Append(d);
    }

    struct Cell { Button btn; Image img; };
    auto cells = std::make_shared<std::vector<Cell>>();
    auto shown = std::make_shared<std::vector<std::wstring>>(total);
    auto bmps = std::make_shared<std::map<std::wstring, Media::Imaging::WriteableBitmap>>();

    for (int i = 0; i < total; i++) {
        Button b;
        b.HorizontalAlignment(HorizontalAlignment::Stretch);
        b.VerticalAlignment(VerticalAlignment::Stretch);
        b.MinWidth(0); b.MinHeight(0);
        b.Padding(Thickness{0, 0, 0, 0});
        b.BorderThickness(Thickness{0, 0, 0, 0});
        b.CornerRadius(CornerRadius{6, 6, 6, 6});
        b.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        Image img;
        img.Width(32); img.Height(32);
        b.Content(img);
        Grid::SetRow(b, i / cols);
        Grid::SetColumn(b, i % cols);
        b.Visibility(Visibility::Collapsed);
        b.Click([shown, i](auto&&, auto&&) {
            std::wstring a = (*shown)[i];
            if (a.empty()) return;
            BumpRecent(a);
            std::thread(ActivateApp, a).detach();
        });
        grid.Children().Append(b);
        cells->push_back(Cell{b, img});
    }

    auto refresh = [=] {
        std::vector<std::pair<std::wstring, std::wstring>> items;   // aumid, name
        std::vector<std::pair<std::wstring, IconData>> need;
        {
            std::lock_guard<std::mutex> lk(g_qlMu);
            for (auto& a : g_recent) {
                if ((int)items.size() >= total) break;
                auto ic = g_icons.find(a);
                if (ic == g_icons.end() || ic->second.w == 0) continue;
                std::wstring nm = a;
                auto ap = g_apps.find(a);
                if (ap != g_apps.end() && !ap->second.name.empty()) nm = ap->second.name;
                items.push_back({a, nm});
                if (!bmps->count(a)) need.push_back({a, ic->second});
            }
        }
        for (auto& n : need) {
            Media::Imaging::WriteableBitmap wb(n.second.w, n.second.h);
            auto pixbuf = wb.PixelBuffer();
            IBufferByteAccessQL* access = nullptr;
            if (SUCCEEDED(((::IUnknown*)winrt::get_abi(pixbuf))->QueryInterface(kIidBufferByteAccess, (void**)&access)) && access) {
                uint8_t* dst = nullptr;
                if (SUCCEEDED(access->Buffer(&dst)) && dst) {
                    memcpy(dst, n.second.px.data(), n.second.px.size());
                    wb.Invalidate();
                    bmps->insert_or_assign(n.first, wb);
                }
                access->Release();
            }
        }
        bool same = true;
        for (int i = 0; i < total; i++) {
            const std::wstring want = i < (int)items.size() ? items[i].first : L"";
            if ((*shown)[i] != want) { same = false; break; }
        }
        if (same) return;
        for (int i = 0; i < total; i++) {
            auto& c = (*cells)[i];
            if (i < (int)items.size()) {
                (*shown)[i] = items[i].first;
                c.img.Source(bmps->at(items[i].first));
                ToolTipService::SetToolTip(c.btn, box_value(hstring(items[i].second)));
                c.btn.Visibility(Visibility::Visible);
            } else {
                (*shown)[i].clear();
                c.btn.Visibility(Visibility::Collapsed);
            }
        }
        Show(empty, items.empty());
    };

    DispatcherTimer t;
    t.Interval(std::chrono::seconds(1));
    t.Tick([=](auto&&, auto&&) { refresh(); });
    t.Start();
    refresh();
}
// ===========================================================================
// System stats (NET / RAM / CPU / GPU tiles)
//   explorer.exe       : collector thread samples PDH / DXGI / D3DKMT and hands every
//                        sample to the Start menu over a named pipe (no files)
//   Start menu process : reads the pipe once per second and draws the tiles
// ===========================================================================
namespace sysstats {

using namespace winrt::Windows::Data::Json;
using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::UI::Xaml::Media;

using XPolygon = winrt::Windows::UI::Xaml::Shapes::Polygon;
using XPolyline = winrt::Windows::UI::Xaml::Shapes::Polyline;

static constexpr int kSamples = 31;     // graph points (about 30 seconds)
static constexpr double kW = 152.0;     // tile width and height in the styler XAML
static constexpr double kH = 152.0;

static HANDLE g_stopEvent = nullptr;
static HANDLE g_thread = nullptr;
static HANDLE g_collectorMutex = nullptr;

static std::wstring Lower(std::wstring s) {
    for (auto& c : s) c = (wchar_t)std::towlower(c);
    return s;
}

static std::wstring Trim(std::wstring s) {
    auto notSpace = [](wchar_t c) { return !iswspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

struct Config {
    std::wstring networkAdapter;
    std::wstring gpuName;
    std::wstring lhmUrl;
};

static std::mutex g_cfgLock;
static Config g_cfg;
static std::atomic<int> g_cfgVersion{0};

static std::wstring ReadStringSetting(PCWSTR name) {
    PCWSTR v = Wh_GetStringSetting(name);
    std::wstring s = Trim(v ? v : L"");
    Wh_FreeStringSetting(v);
    return s;
}

static void LoadSettings() {
    Config c;
    c.networkAdapter = ReadStringSetting(L"networkAdapter");
    c.gpuName = ReadStringSetting(L"gpuName");
    c.lhmUrl = ReadStringSetting(L"lhmUrl");
    std::lock_guard<std::mutex> l(g_cfgLock);
    g_cfg = c;
    g_cfgVersion++;
}

static Config GetConfig() {
    std::lock_guard<std::mutex> l(g_cfgLock);
    return g_cfg;
}

struct Stats {
    long long netUp = -1, netDown = -1;           // bytes per second
    long long ramUsed = -1, ramTotal = -1;        // bytes
    int ramPct10 = -1;                            // tenths of a percent
    int cpuPct10 = -1, cpuMHz = -1, cpuTemp10 = -1;
    int gpuPct10 = -1, gpuTemp10 = -1;
    long long gpuVramUsed = -1, gpuVramTotal = -1;
};

struct NamedVal {
    std::wstring name;
    double v;
};

static PDH_HQUERY g_q = nullptr;
static PDH_HCOUNTER g_cNetIn = nullptr, g_cNetOut = nullptr, g_cCpuUtil = nullptr, g_cCpuPerf = nullptr;
static PDH_HCOUNTER g_cGpuEng = nullptr, g_cGpuMem = nullptr;
static double g_baseMHz = 0;
static ULONGLONG g_installedBytes = 0;
static std::wstring g_gpuLuidStr;
static ULONGLONG g_gpuVramTotal = 0;
static int g_cpuTemp10 = -1;

// minimal D3DKMT declarations (same layout as the Windows driver kit headers)
struct KmtOpenAdapterFromLuid { LUID AdapterLuid; UINT hAdapter; };
struct KmtQueryAdapterInfo { UINT hAdapter; UINT Type; PVOID pPrivateDriverData; UINT PrivateDriverDataSize; };
struct KmtCloseAdapter { UINT hAdapter; };
struct KmtAdapterPerfData {
    UINT PhysicalAdapterIndex;
    ULONGLONG MemoryFrequency;
    ULONGLONG MaxMemoryFrequency;
    ULONGLONG MaxMemoryFrequencyOC;
    ULONGLONG MemoryBandwidth;
    ULONGLONG PCIEBandwidth;
    ULONG FanRPM;
    ULONG Power;
    ULONG Temperature;
    UCHAR PowerStateOverride;
};
typedef LONG(WINAPI* PFN_KmtOpen)(KmtOpenAdapterFromLuid*);
typedef LONG(WINAPI* PFN_KmtQuery)(KmtQueryAdapterInfo*);
typedef LONG(WINAPI* PFN_KmtClose)(KmtCloseAdapter*);
static PFN_KmtOpen g_kmtOpen = nullptr;
static PFN_KmtQuery g_kmtQuery = nullptr;
static PFN_KmtClose g_kmtClose = nullptr;
static UINT g_kmtAdapter = 0;

static const GUID kIidFactory1 = {0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}};

static bool GetScalar(PDH_HCOUNTER h, double& out) {
    PDH_FMT_COUNTERVALUE val = {};
    if (PdhGetFormattedCounterValue(h, PDH_FMT_DOUBLE, nullptr, &val) != ERROR_SUCCESS) return false;
    if (val.CStatus != PDH_CSTATUS_VALID_DATA && val.CStatus != PDH_CSTATUS_NEW_DATA) return false;
    out = val.doubleValue;
    return true;
}

static bool GetArray(PDH_HCOUNTER h, std::vector<NamedVal>& out) {
    DWORD bytes = 0, count = 0;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(h, PDH_FMT_DOUBLE, &bytes, &count, nullptr);
    if (st != static_cast<PDH_STATUS>(PDH_MORE_DATA) || bytes == 0) return false;
    std::vector<BYTE> buf(bytes);
    auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
    st = PdhGetFormattedCounterArrayW(h, PDH_FMT_DOUBLE, &bytes, &count, items);
    if (st != ERROR_SUCCESS) return false;
    out.reserve(count);
    for (DWORD i = 0; i < count; i++) {
        DWORD cs = items[i].FmtValue.CStatus;
        if (cs != PDH_CSTATUS_VALID_DATA && cs != PDH_CSTATUS_NEW_DATA) continue;
        NamedVal nv;
        nv.name = items[i].szName ? items[i].szName : L"";
        nv.v = items[i].FmtValue.doubleValue;
        out.push_back(nv);
    }
    return true;
}

static bool NetIncluded(std::wstring const& nameLower, std::wstring const& filterLower) {
    if (!filterLower.empty()) return nameLower.find(filterLower) != std::wstring::npos;
    static const wchar_t* bad[] = {L"loopback", L"isatap", L"teredo", L"pseudo", L"virtual", L"vmware",
                                   L"virtualbox", L"hyper-v", L"vethernet", L"wan miniport", L"kernel debug",
                                   L"wi-fi direct", L"6to4", L"tunnel", L"bluetooth", L"vpn", L"npcap"};
    for (auto b : bad) {
        if (nameLower.find(b) != std::wstring::npos) return false;
    }
    return true;
}

static int CpuPct10FromTimes() {
    static ULONGLONG pi = 0, pk = 0, pu = 0;
    static bool have = false;
    FILETIME fi, fk, fu;
    if (!GetSystemTimes(&fi, &fk, &fu)) return -1;
    auto q = [](FILETIME f) {
        ULARGE_INTEGER x;
        x.LowPart = f.dwLowDateTime;
        x.HighPart = f.dwHighDateTime;
        return (ULONGLONG)x.QuadPart;
    };
    ULONGLONG i = q(fi), k = q(fk), u = q(fu);
    int result = -1;
    if (have) {
        ULONGLONG di = i - pi, dk = k - pk, du = u - pu;
        ULONGLONG total = dk + du;  // kernel time already includes idle time
        if (total > 0) result = (int)(((total - di) * 1000ULL) / total);
    }
    pi = i; pk = k; pu = u;
    have = true;
    return result;
}

typedef BOOL(WINAPI* PFN_GetInstalledMem)(PULONGLONG);

static void ReadStaticInfo() {
    DWORD mhz = 0, sz = sizeof(mhz);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"~MHz",
                     RRF_RT_REG_DWORD, nullptr, &mhz, &sz) == ERROR_SUCCESS) {
        g_baseMHz = (double)mhz;
    }
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    auto fn = k ? reinterpret_cast<PFN_GetInstalledMem>(GetProcAddress(k, "GetPhysicallyInstalledSystemMemory"))
                : nullptr;
    ULONGLONG kb = 0;
    if (fn && fn(&kb) && kb > 0) g_installedBytes = kb * 1024ULL;
    Wh_Log(L"Base CPU speed %.0f MHz, installed memory %llu bytes", g_baseMHz, (unsigned long long)g_installedBytes);
}

static void SelectGpu(Config const& cfg) {
    if (g_kmtAdapter && g_kmtClose) {
        KmtCloseAdapter c = {g_kmtAdapter};
        g_kmtClose(&c);
    }
    g_kmtAdapter = 0;
    g_gpuLuidStr.clear();
    g_gpuVramTotal = 0;

    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(kIidFactory1, reinterpret_cast<void**>(&factory))) || !factory) {
        Wh_Log(L"DXGI factory unavailable");
        return;
    }
    std::wstring filter = Lower(cfg.gpuName);
    DXGI_ADAPTER_DESC1 best = {};
    bool found = false;
    for (UINT i = 0;; i++) {
        IDXGIAdapter1* a = nullptr;
        if (factory->EnumAdapters1(i, &a) == DXGI_ERROR_NOT_FOUND || !a) break;
        DXGI_ADAPTER_DESC1 d = {};
        a->GetDesc1(&d);
        a->Release();
        if (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
        if (!filter.empty() && Lower(d.Description).find(filter) == std::wstring::npos) continue;
        if (!found || d.DedicatedVideoMemory > best.DedicatedVideoMemory) {
            best = d;
            found = true;
        }
    }
    factory->Release();
    if (!found) {
        Wh_Log(L"No matching GPU found");
        return;
    }

    wchar_t luid[64];
    swprintf(luid, 64, L"luid_0x%08x_0x%08x", (unsigned)best.AdapterLuid.HighPart, (unsigned)best.AdapterLuid.LowPart);
    g_gpuLuidStr = Lower(luid);
    g_gpuVramTotal = (ULONGLONG)best.DedicatedVideoMemory;
    Wh_Log(L"GPU selected: %s (%s)", best.Description, g_gpuLuidStr.c_str());

    HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
    if (!gdi) gdi = LoadLibraryW(L"gdi32.dll");
    if (gdi) {
        g_kmtOpen = reinterpret_cast<PFN_KmtOpen>(GetProcAddress(gdi, "D3DKMTOpenAdapterFromLuid"));
        g_kmtQuery = reinterpret_cast<PFN_KmtQuery>(GetProcAddress(gdi, "D3DKMTQueryAdapterInfo"));
        g_kmtClose = reinterpret_cast<PFN_KmtClose>(GetProcAddress(gdi, "D3DKMTCloseAdapter"));
        if (g_kmtOpen && g_kmtQuery && g_kmtClose) {
            KmtOpenAdapterFromLuid o = {};
            o.AdapterLuid = best.AdapterLuid;
            LONG st = g_kmtOpen(&o);
            if (st == 0) g_kmtAdapter = o.hAdapter;
            else Wh_Log(L"D3DKMTOpenAdapterFromLuid failed: 0x%08X", (unsigned)st);
        }
    }
}

static int ReadGpuTemp10() {
    static bool logged = false;
    if (!g_kmtQuery || !g_kmtAdapter) return -1;
    KmtAdapterPerfData pd = {};
    KmtQueryAdapterInfo q = {};
    q.hAdapter = g_kmtAdapter;
    q.Type = 62;  // adapter performance data
    q.pPrivateDriverData = &pd;
    q.PrivateDriverDataSize = sizeof(pd);
    LONG st = g_kmtQuery(&q);
    if (st != 0) {
        if (!logged) {
            logged = true;
            Wh_Log(L"GPU temperature query failed: 0x%08X", (unsigned)st);
        }
        return -1;
    }
    ULONG t = pd.Temperature;
    if (t == 0) return -1;
    return t >= 200 ? (int)t : (int)t * 10;  // the driver may report tenths of a degree
}

// ---- optional CPU temperature from LibreHardwareMonitor's web server ------

struct WinHttpHandle {
    HINTERNET h = nullptr;
    WinHttpHandle() = default;
    explicit WinHttpHandle(HINTERNET handle) : h(handle) {}
    WinHttpHandle(WinHttpHandle const&) = delete;
    WinHttpHandle& operator=(WinHttpHandle const&) = delete;
    ~WinHttpHandle() {
        if (h) WinHttpCloseHandle(h);
    }
};

static bool HttpGetLocal(std::wstring const& url, std::wstring& out) {
    wchar_t host[256] = {};
    wchar_t path[1024] = {};
    wchar_t extra[2048] = {};
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = ARRAYSIZE(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = ARRAYSIZE(path);
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = ARRAYSIZE(extra);
    if (!WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &uc)) return false;

    WinHttpHandle session(WinHttpOpen(L"StartMenuSystemStats/0.1", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                      WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.h) return false;
    WinHttpSetTimeouts(session.h, 2000, 2000, 2000, 2000);
    WinHttpHandle connect(WinHttpConnect(session.h, host, uc.nPort, 0));
    if (!connect.h) return false;
    std::wstring target = std::wstring(path) + extra;
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    WinHttpHandle req(WinHttpOpenRequest(connect.h, L"GET", target.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
    if (!req.h) return false;
    if (!WinHttpSendRequest(req.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) return false;
    if (!WinHttpReceiveResponse(req.h, nullptr)) return false;

    DWORD status = 0, sz = sizeof(status);
    if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX) ||
        status != 200) {
        return false;
    }
    std::string body;
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req.h, &avail)) return false;
        if (avail == 0) break;
        size_t old = body.size();
        body.resize(old + avail);
        DWORD read = 0;
        if (!WinHttpReadData(req.h, &body[old], avail, &read)) return false;
        body.resize(old + read);
        if (body.size() > 4 * 1024 * 1024) return false;
    }
    if (body.empty()) return false;
    int n = MultiByteToWideChar(CP_UTF8, 0, body.data(), (int)body.size(), nullptr, 0);
    if (n <= 0) return false;
    out.assign((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, body.data(), (int)body.size(), out.data(), n);
    return true;
}

static bool HasAny(std::wstring const& lowerName, std::initializer_list<const wchar_t*> keys) {
    for (auto k : keys) {
        if (lowerName.find(k) != std::wstring::npos) return true;
    }
    return false;
}

struct LhmResult {
    double cpu = -1;
    int cpuScore = 0;
};

// hw: 0 = unknown hardware, 1 = CPU, 2 = GPU
static void LhmWalk(JsonObject const& node, int hw, LhmResult& r) {
    std::wstring text{std::wstring_view(node.GetNamedString(L"Text", L""))};
    std::wstring low = Lower(text);
    if (HasAny(low, {L"ryzen", L"intel core", L"core i", L"xeon", L"threadripper", L"athlon", L"pentium"})) hw = 1;
    else if (HasAny(low, {L"radeon", L"geforce", L"nvidia", L"rtx", L"gtx", L"intel arc"})) hw = 2;

    std::wstring value{std::wstring_view(node.GetNamedString(L"Value", L""))};
    if (hw == 1 && value.find(L"\u00B0C") != std::wstring::npos) {
        double t = wcstod(value.c_str(), nullptr);
        int score = 1;
        if (HasAny(low, {L"tctl", L"cpu package"})) score = 4;
        else if (HasAny(low, {L"core max", L"tdie"})) score = 3;
        else if (HasAny(low, {L"package"})) score = 2;
        if (score > r.cpuScore) {
            r.cpuScore = score;
            r.cpu = t;
        }
    }
    if (node.HasKey(L"Children")) {
        auto arr = node.GetNamedArray(L"Children");
        for (uint32_t i = 0; i < arr.Size(); i++) {
            LhmWalk(arr.GetObjectAt(i), hw, r);
        }
    }
}

static void UpdateCpuTempFromLhm(std::wstring const& url) {
    static bool logged = false;
    g_cpuTemp10 = -1;
    if (url.empty()) return;
    try {
        std::wstring text;
        if (!HttpGetLocal(url, text)) {
            if (!logged) {
                logged = true;
                Wh_Log(L"Could not reach LibreHardwareMonitor at %s", url.c_str());
            }
            return;
        }
        LhmResult r;
        LhmWalk(JsonObject::Parse(winrt::hstring(text)), 0, r);
        if (r.cpuScore > 0) g_cpuTemp10 = (int)std::lround(r.cpu * 10.0);
    } catch (...) {
        if (!logged) {
            logged = true;
            Wh_Log(L"Could not read the LibreHardwareMonitor data");
        }
    }
}

// ---- collector setup and sampling -----------------------------------------

static void CollectorInit() {
    if (PdhOpenQueryW(nullptr, 0, &g_q) != ERROR_SUCCESS) {
        g_q = nullptr;
        Wh_Log(L"PdhOpenQuery failed");
        return;
    }
    auto add = [](const wchar_t* path, PDH_HCOUNTER& h) {
        if (PdhAddEnglishCounterW(g_q, path, 0, &h) != ERROR_SUCCESS) {
            h = nullptr;
            Wh_Log(L"Counter not available: %s", path);
        }
    };
    add(L"\\Network Interface(*)\\Bytes Received/sec", g_cNetIn);
    add(L"\\Network Interface(*)\\Bytes Sent/sec", g_cNetOut);
    add(L"\\Processor Information(_Total)\\% Processor Utility", g_cCpuUtil);
    if (!g_cCpuUtil) add(L"\\Processor(_Total)\\% Processor Time", g_cCpuUtil);
    add(L"\\Processor Information(_Total)\\% Processor Performance", g_cCpuPerf);
    add(L"\\GPU Engine(*)\\Utilization Percentage", g_cGpuEng);
    add(L"\\GPU Adapter Memory(*)\\Dedicated Usage", g_cGpuMem);
    PdhCollectQueryData(g_q);
    ReadStaticInfo();
}

static void CollectorShutdown() {
    if (g_kmtAdapter && g_kmtClose) {
        KmtCloseAdapter c = {g_kmtAdapter};
        g_kmtClose(&c);
        g_kmtAdapter = 0;
    }
    if (g_q) {
        PdhCloseQuery(g_q);
        g_q = nullptr;
    }
}

static Stats CollectorSample(Config const& cfg) {
    Stats s;
    if (g_q) PdhCollectQueryData(g_q);

    // network
    {
        std::vector<NamedVal> in, out;
        std::wstring filter = Lower(cfg.networkAdapter);
        bool okIn = g_cNetIn && GetArray(g_cNetIn, in);
        bool okOut = g_cNetOut && GetArray(g_cNetOut, out);
        if (okIn && okOut) {
            double sumIn = 0, sumOut = 0;
            for (auto const& e : in) {
                if (NetIncluded(Lower(e.name), filter)) sumIn += e.v;
            }
            for (auto const& e : out) {
                if (NetIncluded(Lower(e.name), filter)) sumOut += e.v;
            }
            s.netDown = (long long)std::llround(sumIn);
            s.netUp = (long long)std::llround(sumOut);
        }
    }

    // memory
    {
        MEMORYSTATUSEX ms = {};
        ms.dwLength = sizeof(ms);
        if (GlobalMemoryStatusEx(&ms) && ms.ullTotalPhys > 0) {
            ULONGLONG used = ms.ullTotalPhys - ms.ullAvailPhys;
            s.ramUsed = (long long)used;
            s.ramPct10 = (int)((used * 1000ULL + ms.ullTotalPhys / 2) / ms.ullTotalPhys);
            s.ramTotal = (long long)(g_installedBytes ? g_installedBytes : ms.ullTotalPhys);
        }
    }

    // processor
    {
        double v = 0;
        if (g_cCpuUtil && GetScalar(g_cCpuUtil, v)) {
            s.cpuPct10 = (int)std::lround(std::clamp(v, 0.0, 100.0) * 10.0);
        } else {
            int p = CpuPct10FromTimes();
            if (p >= 0) s.cpuPct10 = p;
        }
        if (g_baseMHz > 0) {
            double perf = 0;
            if (g_cCpuPerf && GetScalar(g_cCpuPerf, perf) && perf > 0) {
                s.cpuMHz = (int)std::lround(g_baseMHz * perf / 100.0);
            } else {
                s.cpuMHz = (int)g_baseMHz;
            }
        }
        s.cpuTemp10 = g_cpuTemp10;
    }

    // graphics card
    {
        const std::wstring luid = g_gpuLuidStr;
        if (g_cGpuEng) {
            std::vector<NamedVal> v;
            if (GetArray(g_cGpuEng, v)) {
                std::map<std::wstring, double> engines;
                for (auto const& e : v) {
                    std::wstring n = Lower(e.name);
                    if (!luid.empty() && n.find(luid) == std::wstring::npos) continue;
                    size_t p = n.find(L"luid_");
                    engines[p == std::wstring::npos ? n : n.substr(p)] += e.v;
                }
                double best = 0;
                for (auto const& kv : engines) best = std::max(best, kv.second);
                s.gpuPct10 = (int)std::lround(std::clamp(best, 0.0, 100.0) * 10.0);
            }
        }
        if (g_cGpuMem) {
            std::vector<NamedVal> v;
            if (GetArray(g_cGpuMem, v)) {
                double used = -1;
                for (auto const& e : v) {
                    std::wstring n = Lower(e.name);
                    if (!luid.empty() && n.find(luid) == std::wstring::npos) continue;
                    used = std::max(used, e.v);
                }
                if (used >= 0) s.gpuVramUsed = (long long)used;
            }
        }
        if (g_gpuVramTotal > 0) s.gpuVramTotal = (long long)g_gpuVramTotal;
        s.gpuTemp10 = ReadGpuTemp10();
    }
    return s;
}

// ---------------------------------------------------------------------------
// Named pipe: collector (server, explorer.exe) -> Start menu (client)
// ---------------------------------------------------------------------------

static const wchar_t* kPipeName = L"\\\\.\\pipe\\StartMenuWidgetsStats";
static constexpr uint32_t kMagic = 0x53575354;

struct PipeFrame {
    uint32_t magic;
    uint32_t size;
    ULONGLONG stamp;   // GetTickCount64 is system wide, so the reader can check freshness
    Stats s;
};

struct PipeServer {
    HANDLE pipe = INVALID_HANDLE_VALUE;
    HANDLE connEvt = nullptr;
    HANDLE writeEvt = nullptr;
    OVERLAPPED connOv = {};
    OVERLAPPED writeOv = {};
    bool connected = false;
    bool connecting = false;

    bool Open() {
        // the Start menu is a sandboxed (AppContainer) process: let ALL APPLICATION PACKAGES read the pipe
        std::wstring sddl = L"D:(A;;GA;;;SY)(A;;GA;;;BA)";
        std::wstring sid = CurrentUserSid();
        if (!sid.empty()) sddl += L"(A;;GA;;;" + sid + L")";
        sddl += L"(A;;GR;;;S-1-15-2-1)";

        PSECURITY_DESCRIPTOR psd = nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1, &psd, nullptr)) {
            Wh_Log(L"Could not build the pipe security descriptor (error %lu)", GetLastError());
            return false;
        }
        SECURITY_ATTRIBUTES sa = {};
        sa.nLength = sizeof(sa);
        sa.lpSecurityDescriptor = psd;
        sa.bInheritHandle = FALSE;
        pipe = CreateNamedPipeW(kPipeName,
                                PIPE_ACCESS_OUTBOUND | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                                1, 4096, 4096, 0, &sa);
        DWORD err = GetLastError();
        LocalFree(psd);
        if (pipe == INVALID_HANDLE_VALUE) {
            Wh_Log(L"Could not create the stats pipe (error %lu)", err);
            return false;
        }
        connEvt = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        writeEvt = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        BeginConnect();
        return true;
    }

    void BeginConnect() {
        connected = false;
        connecting = false;
        ResetEvent(connEvt);
        ZeroMemory(&connOv, sizeof(connOv));
        connOv.hEvent = connEvt;
        if (ConnectNamedPipe(pipe, &connOv)) {
            connected = true;
            return;
        }
        DWORD e = GetLastError();
        if (e == ERROR_IO_PENDING) connecting = true;
        else if (e == ERROR_PIPE_CONNECTED) connected = true;
        else Wh_Log(L"ConnectNamedPipe failed (error %lu)", e);
    }

    void Drop() {
        DisconnectNamedPipe(pipe);
        BeginConnect();
    }

    void Publish(Stats const& s) {
        if (pipe == INVALID_HANDLE_VALUE) return;
        if (connecting && WaitForSingleObject(connEvt, 0) == WAIT_OBJECT_0) {
            connecting = false;
            connected = true;
        }
        if (!connected) return;

        static bool loggedConnect = false;
        if (!loggedConnect) {
            loggedConnect = true;
            Wh_Log(L"Start menu connected to the stats pipe");
        }

        PipeFrame f = {};
        f.magic = kMagic;
        f.size = sizeof(PipeFrame);
        f.stamp = GetTickCount64();
        f.s = s;

        ResetEvent(writeEvt);
        ZeroMemory(&writeOv, sizeof(writeOv));
        writeOv.hEvent = writeEvt;
        DWORD n = 0;
        BOOL ok = WriteFile(pipe, &f, sizeof(f), nullptr, &writeOv);
        if (!ok && GetLastError() == ERROR_IO_PENDING) {
            if (WaitForSingleObject(writeEvt, 500) != WAIT_OBJECT_0) CancelIoEx(pipe, &writeOv);
            ok = GetOverlappedResult(pipe, &writeOv, &n, TRUE);
        } else if (ok) {
            ok = GetOverlappedResult(pipe, &writeOv, &n, TRUE);
        }
        if (!ok || n != sizeof(f)) {
            loggedConnect = false;
            Drop();   // reader went away (or stopped reading): wait for the next one
        }
    }

    void Close() {
        if (pipe != INVALID_HANDLE_VALUE) {
            CancelIoEx(pipe, nullptr);
            DisconnectNamedPipe(pipe);
            CloseHandle(pipe);
            pipe = INVALID_HANDLE_VALUE;
        }
        if (connEvt) { CloseHandle(connEvt); connEvt = nullptr; }
        if (writeEvt) { CloseHandle(writeEvt); writeEvt = nullptr; }
    }
};

static DWORD WINAPI CollectorWorker(LPVOID) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }
    {
        PipeServer pipe;
        pipe.Open();
        CollectorInit();

        int cfgVer = -1;
        int tick = 0;
        for (;;) {
            Config cfg = GetConfig();
            int v = g_cfgVersion.load();
            if (v != cfgVer) {
                cfgVer = v;
                SelectGpu(cfg);
                tick = 0;
            }
            if (tick % 2 == 0) UpdateCpuTempFromLhm(cfg.lhmUrl);
            tick++;

            Stats s = CollectorSample(cfg);
            pipe.Publish(s);
            if (WaitForSingleObject(g_stopEvent, 1000) == WAIT_OBJECT_0) break;
        }
        CollectorShutdown();
        pipe.Close();
    }
    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Renderer (runs inside the Start menu process)
// ---------------------------------------------------------------------------

struct Series {
    std::wstring fill;  // polygon name, empty for a plain line
    std::wstring line;  // polyline name
    std::vector<float> v;
    float maxh;
};

struct UiFrame {
    int version = 0;
    std::map<std::wstring, std::wstring> text;
    std::map<std::wstring, bool> visible;
    std::vector<Series> graphs;
    double gridOffset = 0;
};

struct Tiles {
    std::map<std::wstring, FrameworkElement> el;
    std::map<std::wstring, TranslateTransform> tt;
    bool valid = false;
    DWORD owner = 0;
};

static std::mutex g_tilesLock;
static Tiles g_t;
static int g_appliedVersion = -1;

template <typename T>
static T El(const wchar_t* name) {
    auto it = g_t.el.find(name);
    if (it == g_t.el.end()) return T{nullptr};
    return it->second.try_as<T>();
}

static PointCollection MakePoints(std::vector<float> const& v, float maxh, bool closed, float width,float height) {
    PointCollection points;
    int count=std::min((int)v.size(),width>1.5*kTile?2*kSamples-1:kSamples);
    if(count<2) return points;
    if(closed) points.Append(Point{0,height});
    for(int i=0;i<count;++i) {
        float fraction=v[v.size()-count+i]*maxh/(float)(kH-1);
        points.Append(Point{width*i/(count-1),(height-1)*(1-fraction)});
    }
    if(closed) points.Append(Point{width,height});
    return points;
}

// called on the UI thread right after a stat tile has been created
static void Register(FrameworkElement const& root, std::initializer_list<const wchar_t*> names) {
    std::lock_guard<std::mutex> l(g_tilesLock);
    DWORD me = GetCurrentThreadId();
    if (g_t.owner != me) g_t = Tiles{};
    g_t.owner = me;
    for (auto n : names) {
        auto fe = root.FindName(n).try_as<FrameworkElement>();
        if (!fe) continue;
        g_t.el.insert_or_assign(std::wstring(n), fe);
        g_t.tt.erase(std::wstring(n));
    }
    g_t.valid = !g_t.el.empty();
    g_appliedVersion = -1;
}

static void ApplyOnUiThread(std::shared_ptr<UiFrame> f) {
    try {
        std::lock_guard<std::mutex> l(g_tilesLock);
        if (!g_t.valid || g_t.owner != GetCurrentThreadId()) return;

        if (g_appliedVersion == f->version) return;

        for (auto const& kv : f->text) {
            auto tb = El<TextBlock>(kv.first.c_str());
            if (tb) tb.Text(winrt::hstring(kv.second));
        }
        for (auto const& kv : f->visible) {
            auto fe = El<FrameworkElement>(kv.first.c_str());
            if (fe) fe.Visibility(kv.second ? Visibility::Visible : Visibility::Collapsed);
        }
        for (auto const& g : f->graphs) {
            auto pl = El<XPolyline>(g.line.c_str());
            if (!pl || !pl.IsLoaded()) continue;
            auto graph=pl.Parent().as<Canvas>();
            float width=(float)graph.ActualWidth(), height=(float)graph.ActualHeight();
            if(width<=0 || height<=0) continue;
            if (!g.fill.empty()) {
                auto pg = El<XPolygon>(g.fill.c_str());
                if (pg) pg.Points(MakePoints(g.v, g.maxh, true,width,height));
            }
            pl.Points(MakePoints(g.v,g.maxh,false,width,height));
        }
        for (auto nm : {L"NetGridV", L"RamGridV", L"CpuGridV", L"GpuGridV"}) {
            auto cv = El<Canvas>(nm);
            if (!cv) continue;
            auto it = g_t.tt.find(nm);
            if (it == g_t.tt.end()) {
                TranslateTransform t;
                cv.RenderTransform(t);
                it = g_t.tt.emplace(nm, t).first;
            }
            it->second.X(-f->gridOffset);
        }
        g_appliedVersion = f->version;
    } catch (...) {
    }
}

static void DispatchToViews(std::shared_ptr<UiFrame> f) {
    try {
        for (auto const& view : CoreApplication::Views()) {
            try {
                view.Dispatcher().RunAsync(CoreDispatcherPriority::Low, [f]() { ApplyOnUiThread(f); });
            } catch (...) {
            }
        }
    } catch (...) {
    }
}

// ---- turning numbers into text and graph shapes ---------------------------

static std::wstring Fmt(double v, int decimals) {
    long long scale = decimals == 1 ? 10 : 100;
    long long n = (long long)std::llround(v * (double)scale);
    long long ip = n / scale;
    long long fp = n % scale;
    if (fp < 0) fp = -fp;
    std::wstring f = std::to_wstring(fp);
    while ((int)f.size() < decimals) f = L"0" + f;
    return std::to_wstring(ip) + L"." + f;
}

static std::wstring RateText(long long bytesPerSec) {
    double b = (double)bytesPerSec;
    if (b >= 1048576.0) return Fmt(b / 1048576.0, 1) + L" MB/s";
    if (b >= 1024.0) return std::to_wstring((long long)std::llround(b / 1024.0)) + L" KB/s";
    return L"0 KB/s";
}

static std::wstring PctText(int pct10) {
    return std::to_wstring((long long)std::llround(pct10 / 10.0)) + L"%";
}

static std::wstring TempText(int temp10) {
    return L"(" + std::to_wstring((long long)std::llround(temp10 / 10.0)) + L"\u00B0C)";
}

static std::wstring GibText(long long bytes, int decimals) {
    return Fmt((double)bytes / 1073741824.0, decimals);
}

struct History {
    std::deque<double> netIn, netOut, ram, cpu, gpu;
    History()
        : netIn(2*kSamples-1, 0.0), netOut(2*kSamples-1, 0.0), ram(2*kSamples-1, 0.0), cpu(2*kSamples-1, 0.0), gpu(2*kSamples-1, 0.0) {}
};

static void Push(std::deque<double>& d, double v) {
    d.push_back(v);
    while ((int)d.size() > 2*kSamples-1) d.pop_front();
}

static std::vector<float> Normalize(std::deque<double> const& d, double scale) {
    std::vector<float> out;
    out.reserve(d.size());
    for (double v : d) out.push_back((float)std::clamp(v / scale, 0.0, 1.0));
    return out;
}

static std::shared_ptr<UiFrame> BuildFrame(bool ok, Stats const& s, History& h, double& gridOffset, int version) {
    auto f = std::make_shared<UiFrame>();
    f->version = version;

    Push(h.netIn, (ok && s.netDown >= 0) ? (double)s.netDown : 0.0);
    Push(h.netOut, (ok && s.netUp >= 0) ? (double)s.netUp : 0.0);
    Push(h.ram, (ok && s.ramPct10 >= 0) ? s.ramPct10 / 10.0 : 0.0);
    Push(h.cpu, (ok && s.cpuPct10 >= 0) ? s.cpuPct10 / 10.0 : 0.0);
    Push(h.gpu, (ok && s.gpuPct10 >= 0) ? s.gpuPct10 / 10.0 : 0.0);

    // network graph scales to the biggest value currently on screen
    double mx = 32.0 * 1024.0;
    for (double v : h.netIn) mx = std::max(mx, v);
    for (double v : h.netOut) mx = std::max(mx, v);
    f->graphs.push_back({L"NetFill", L"NetLine", Normalize(h.netIn, mx), 96.0f});
    f->graphs.push_back({L"", L"NetSendLine", Normalize(h.netOut, mx), 96.0f});
    f->graphs.push_back({L"RamFill", L"RamLine", Normalize(h.ram, 100.0), (float)(kH - 1.0)});
    f->graphs.push_back({L"CpuFill", L"CpuLine", Normalize(h.cpu, 100.0), (float)(kH - 1.0)});
    f->graphs.push_back({L"GpuFill", L"GpuLine", Normalize(h.gpu, 100.0), (float)(kH - 1.0)});

    auto& t = f->text;
    t[L"NetUpValue"] = (ok && s.netUp >= 0) ? L": " + RateText(s.netUp) : L": --";
    t[L"NetDownValue"] = (ok && s.netDown >= 0) ? L": " + RateText(s.netDown) : L": --";

    t[L"RamPercent"] = (ok && s.ramPct10 >= 0) ? PctText(s.ramPct10) : L"--";
    if (ok && s.ramUsed >= 0 && s.ramTotal > 0) {
        t[L"RamUsage"] = GibText(s.ramUsed, 1) + L" / " + GibText(s.ramTotal, 0).substr(0, std::wstring::npos) + L" GB";
    } else {
        t[L"RamUsage"] = L"-- / -- GB";
    }

    t[L"CpuPercent"] = (ok && s.cpuPct10 >= 0) ? PctText(s.cpuPct10) : L"--";
    t[L"CpuFreq"] = (ok && s.cpuMHz > 0) ? Fmt(s.cpuMHz / 1000.0, 2) + L" GHz" : L"-- GHz";
    bool cpuTemp = ok && s.cpuTemp10 >= 0;
    if (cpuTemp) t[L"CpuTemp"] = TempText(s.cpuTemp10);
    f->visible[L"CpuTemp"] = cpuTemp;

    t[L"GpuPercent"] = (ok && s.gpuPct10 >= 0) ? PctText(s.gpuPct10) : L"--";
    if (ok && s.gpuVramUsed >= 0 && s.gpuVramTotal > 0) {
        t[L"GpuVram"] = GibText(s.gpuVramUsed, 1) + L" / " + GibText(s.gpuVramTotal, 0) + L" GB";
    } else {
        t[L"GpuVram"] = L"-- / -- GB";
    }
    bool gpuTemp = ok && s.gpuTemp10 >= 0;
    if (gpuTemp) t[L"GpuTemp"] = TempText(s.gpuTemp10);
    f->visible[L"GpuTemp"] = gpuTemp;

    // the grid drifts left by one graph step per second
    gridOffset = std::fmod(gridOffset + kW / (kSamples - 1), 19.0);
    f->gridOffset = gridOffset;
    return f;
}

// used when the collector in explorer.exe is not reachable: RAM and CPU can be read in-process
static Stats LocalFallback() {
    Stats s;
    MEMORYSTATUSEX ms = {};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms) && ms.ullTotalPhys > 0) {
        ULONGLONG used = ms.ullTotalPhys - ms.ullAvailPhys;
        s.ramUsed = (long long)used;
        s.ramPct10 = (int)((used * 1000ULL + ms.ullTotalPhys / 2) / ms.ullTotalPhys);
        s.ramTotal = (long long)ms.ullTotalPhys;
    }
    int p = CpuPct10FromTimes();
    if (p >= 0) s.cpuPct10 = p;
    return s;
}

static DWORD WINAPI UiWorker(LPVOID) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }
    {
        History hist;
        double gridOffset = 0;
        int version = 0;
        HANDLE pipe = INVALID_HANDLE_VALUE;
        Stats last;
        ULONGLONG stamp = 0;
        bool haveFrame = false;
        int lastState = -1;
        ULONGLONG lastOpenLog = 0;
        for (;;) {
            if (pipe == INVALID_HANDLE_VALUE) {
                pipe = CreateFileW(kPipeName, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (pipe == INVALID_HANDLE_VALUE) {
                    ULONGLONG t = GetTickCount64();
                    if (lastOpenLog == 0 || t - lastOpenLog > 30000) {
                        lastOpenLog = t;
                        Wh_Log(L"Cannot open the stats pipe (error %lu). Is the collector running in explorer.exe?",
                               GetLastError());
                    }
                }
            }
            if (pipe != INVALID_HANDLE_VALUE) {
                for (;;) {  // take everything that is queued, keep the newest sample
                    DWORD avail = 0;
                    if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &avail, nullptr)) {
                        CloseHandle(pipe);
                        pipe = INVALID_HANDLE_VALUE;
                        break;
                    }
                    if (avail < sizeof(PipeFrame)) break;
                    PipeFrame fr = {};
                    DWORD rd = 0;
                    if (!ReadFile(pipe, &fr, sizeof(fr), &rd, nullptr) || rd != sizeof(fr)) {
                        CloseHandle(pipe);
                        pipe = INVALID_HANDLE_VALUE;
                        break;
                    }
                    if (fr.magic == kMagic && fr.size == sizeof(PipeFrame)) {
                        last = fr.s;
                        stamp = fr.stamp;
                        haveFrame = true;
                    }
                }
            }

            ULONGLONG now = GetTickCount64();
            bool fresh = haveFrame && (now < stamp || (now - stamp) < 5000);
            if ((int)fresh != lastState) {
                lastState = (int)fresh;
                Wh_Log(L"%s", fresh ? L"Receiving stats from the collector" : L"No fresh stats from the collector");
            }
            Stats s = fresh ? last : LocalFallback();
            DispatchToViews(BuildFrame(true, s, hist, gridOffset, ++version));
            if (WaitForSingleObject(g_stopEvent, 1000) == WAIT_OBJECT_0) break;
        }
        if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    }
    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

// ---- tile wiring (the main mod calls these right after it creates each tile) ----

static void WireNet(FrameworkElement const& r) {
    Register(r, {L"NetGridV", L"NetFill", L"NetLine", L"NetSendLine", L"NetUpValue", L"NetDownValue"});
}
static void WireRam(FrameworkElement const& r) {
    Register(r, {L"RamGridV", L"RamFill", L"RamLine", L"RamPercent", L"RamUsage"});
}
static void WireCpu(FrameworkElement const& r) {
    Register(r, {L"CpuGridV", L"CpuFill", L"CpuLine", L"CpuPercent", L"CpuTemp", L"CpuFreq"});
}
static void WireGpu(FrameworkElement const& r) {
    Register(r, {L"GpuGridV", L"GpuFill", L"GpuLine", L"GpuPercent", L"GpuTemp", L"GpuVram"});
}

// ---- lifecycle ----

static bool AcquireCollectorRole() {
    g_collectorMutex = CreateMutexW(nullptr, FALSE, L"Local\\StartMenuWidgetsStatsCollector");
    if (!g_collectorMutex) return false;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(g_collectorMutex);
        g_collectorMutex = nullptr;
        return false;
    }
    return true;
}

static bool Start(bool isUi) {
    if (!isUi && !AcquireCollectorRole()) {
        Wh_Log(L"Another stats collector is already running");
        return true;
    }
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, isUi ? UiWorker : CollectorWorker, nullptr, 0, nullptr);
    return g_stopEvent && g_thread;
}

static void Stop() {
    if (g_stopEvent) SetEvent(g_stopEvent);
    if (g_thread) {
        WaitForSingleObject(g_thread, 5000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }
    if (g_collectorMutex) {
        CloseHandle(g_collectorMutex);
        g_collectorMutex = nullptr;
    }
}

}  // namespace sysstats

// ===========================================================================
// Media widget (Music tile): current media session, art, seekbar and controls
// ===========================================================================
namespace mediaw {

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Media::Control;
using namespace winrt::Windows::Storage::Streams;
using namespace winrt::Windows::UI::Xaml::Input;
using namespace winrt::Windows::UI::Xaml::Media;
using namespace winrt::Windows::UI::Xaml::Media::Imaging;

using IInsp = winrt::Windows::Foundation::IInspectable;
using winrt::Windows::UI::ColorHelper;

struct MediaState {
    bool hasSession = false;
    bool playing = false;
    bool light = false;  // system (Start) theme is light
    std::wstring app;
    std::wstring title;
    std::wstring artist;
    double progress = 0;  // 0..100
    int64_t startTicks = 0;
    int64_t endTicks = 0;
    std::wstring artKey;
    InMemoryRandomAccessStream art{nullptr};
};

struct ArtCache {
    std::wstring key;
    InMemoryRandomAccessStream stream{nullptr};
    int retries = 0;
};

struct Ui {
    TextBlock app{nullptr}, title{nullptr}, artist{nullptr}, glyph{nullptr};
    Border art{nullptr}, bg{nullptr}, tint{nullptr}, seekTrack{nullptr}, seekFill{nullptr};
    Grid seekHost{nullptr};
    FrameworkElement seekThumb{nullptr};
    Button prev{nullptr}, play{nullptr}, next{nullptr};
    winrt::event_token tokens[10]{};
    bool hooked = false;
    bool valid = false;
    DWORD ownerThread = 0;
};

static HANDLE g_stopEvent = nullptr;
static HANDLE g_thread = nullptr;

static std::mutex g_sessionLock;
static GlobalSystemMediaTransportControlsSession g_session{nullptr};

static std::mutex g_widgetLock;
static Ui g_w;
static std::wstring g_appliedArtKey;
static int g_appliedHasArt = -1;
static int g_appliedLight = -1;

// seekbar interaction (UI thread only)
static bool g_dragging = false;
static bool g_hover = false;
static double g_holdFrac = 0;
static ULONGLONG g_holdUntil = 0;
static int64_t g_startTicks = 0;
static int64_t g_endTicks = 0;

template <typename Async>
static auto WaitFor(Async const& op, int seconds = 3) {
    if (op.wait_for(std::chrono::seconds(seconds)) !=
        winrt::Windows::Foundation::AsyncStatus::Completed) {
        op.Cancel();
        throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
    }
    return op.GetResults();
}

static bool SystemUsesLightTheme() {
    DWORD v = 0, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER,
                     L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS) {
        return v != 0;
    }
    return false;
}

static std::wstring FriendlyAppName(winrt::hstring const& idh) {
    std::wstring id{std::wstring_view(idh)};
    std::wstring low = id;
    std::transform(low.begin(), low.end(), low.begin(),
                   [](wchar_t c) { return (wchar_t)std::towlower(c); });
    auto has = [&](const wchar_t* s) { return low.find(s) != std::wstring::npos; };
    if (has(L"spotify")) return L"Spotify";
    if (has(L"msedge")) return L"Edge";
    if (has(L"chrome")) return L"Chrome";
    if (has(L"firefox")) return L"Firefox";
    if (has(L"zunemusic") || has(L"mediaplayer")) return L"Media Player";
    if (has(L"vlc")) return L"VLC";
    auto bang = id.find(L'!');
    if (bang != std::wstring::npos) id = id.substr(bang + 1);
    if (id.size() > 4 && _wcsicmp(id.c_str() + id.size() - 4, L".exe") == 0)
        id.resize(id.size() - 4);
    return id.empty() ? L"Music" : id;
}

static InMemoryRandomAccessStream LoadArt(
    GlobalSystemMediaTransportControlsSessionMediaProperties const& props) {
    auto ref = props.Thumbnail();
    if (!ref) return InMemoryRandomAccessStream{nullptr};

    auto src = WaitFor(ref.OpenReadAsync());
    uint64_t size = src.Size();
    if (size == 0 || size > 8 * 1024 * 1024) return InMemoryRandomAccessStream{nullptr};

    DataReader reader(src.GetInputStreamAt(0));
    WaitFor(reader.LoadAsync((uint32_t)size));
    std::vector<uint8_t> bytes((size_t)size);
    reader.ReadBytes(bytes);

    InMemoryRandomAccessStream mem;
    DataWriter writer(mem.GetOutputStreamAt(0));
    writer.WriteBytes(bytes);
    WaitFor(writer.StoreAsync());
    WaitFor(writer.FlushAsync());
    writer.DetachStream();
    mem.Seek(0);
    return mem;
}

static std::shared_ptr<MediaState> BuildState(
    GlobalSystemMediaTransportControlsSessionManager const& mgr, ArtCache& cache) {
    auto st = std::make_shared<MediaState>();
    st->light = SystemUsesLightTheme();

    auto session = mgr.GetCurrentSession();
    {
        std::lock_guard<std::mutex> l(g_sessionLock);
        g_session = session;
    }
    if (!session) return st;

    st->hasSession = true;
    st->app = FriendlyAppName(session.SourceAppUserModelId());
    st->playing = session.GetPlaybackInfo().PlaybackStatus() ==
                  GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;

    auto props = WaitFor(session.TryGetMediaPropertiesAsync());
    st->title = std::wstring(std::wstring_view(props.Title()));
    st->artist = std::wstring(std::wstring_view(props.Artist()));

    auto tl = session.GetTimelineProperties();
    auto start = tl.StartTime();
    auto end = tl.EndTime();
    auto pos = tl.Position();
    if (st->playing) pos += (winrt::clock::now() - tl.LastUpdatedTime());
    double range = (double)(end - start).count();
    if (range > 0) {
        st->startTicks = (int64_t)start.count();
        st->endTicks = (int64_t)end.count();
        st->progress = std::clamp((double)(pos - start).count() / range * 100.0, 0.0, 100.0);
    }

    std::wstring key = st->app + L"|" + st->title + L"|" + st->artist + L"|" +
                       std::wstring(std::wstring_view(props.AlbumTitle()));
    bool reload = false;
    if (key != cache.key) {
        cache.key = key;
        cache.stream = InMemoryRandomAccessStream{nullptr};
        cache.retries = 0;
        reload = true;
    } else if (!cache.stream && cache.retries < 10) {
        cache.retries++;
        reload = true;
    }
    if (reload) {
        try {
            cache.stream = LoadArt(props);
        } catch (...) {
            cache.stream = InMemoryRandomAccessStream{nullptr};
        }
    }
    st->art = cache.stream;
    st->artKey = key;
    return st;
}

static void DoControl(int cmd) {
    GlobalSystemMediaTransportControlsSession s{nullptr};
    {
        std::lock_guard<std::mutex> l(g_sessionLock);
        s = g_session;
    }
    if (!s) return;
    try {
        if (cmd == 0) (void)s.TrySkipPreviousAsync();
        else if (cmd == 1) (void)s.TryTogglePlayPauseAsync();
        else (void)s.TrySkipNextAsync();
    } catch (...) {
    }
}

static void DoSeek(double frac) {
    if (g_endTicks <= g_startTicks) return;
    GlobalSystemMediaTransportControlsSession s{nullptr};
    {
        std::lock_guard<std::mutex> l(g_sessionLock);
        s = g_session;
    }
    if (!s) return;
    int64_t target = g_startTicks + (int64_t)(frac * (double)(g_endTicks - g_startTicks));
    try {
        (void)s.TryChangePlaybackPositionAsync(target);
    } catch (...) {
    }
}

static SolidColorBrush MakeBrush(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return SolidColorBrush(ColorHelper::FromArgb(a, r, g, b));
}

static void SetSeekVisual(double frac) {
    double w = g_w.seekHost.ActualWidth();
    if (w <= 0) return;
    frac = std::clamp(frac, 0.0, 1.0);
    g_w.seekFill.Width(frac * w);
    double x = std::clamp(frac * w - 7.0, 0.0, std::max(0.0, w - 14.0));
    g_w.seekThumb.Margin(Thickness{x, 0, 0, 0});
}

static double FracFromEvent(PointerRoutedEventArgs const& e) {
    double w = g_w.seekHost.ActualWidth();
    if (w <= 0) return 0;
    double x = e.GetCurrentPoint(g_w.seekHost).Position().X;
    return std::clamp(x / w, 0.0, 1.0);
}

static void HookControls() {
    g_w.tokens[0] = g_w.prev.Click([](auto&&, auto&&) { DoControl(0); });
    g_w.tokens[1] = g_w.play.Click([](auto&&, auto&&) { DoControl(1); });
    g_w.tokens[2] = g_w.next.Click([](auto&&, auto&&) { DoControl(2); });

    g_w.tokens[3] = g_w.seekHost.PointerEntered([](IInsp const&, PointerRoutedEventArgs const&) {
        g_hover = true;
        g_w.seekThumb.Visibility(Visibility::Visible);
    });
    g_w.tokens[4] = g_w.seekHost.PointerExited([](IInsp const&, PointerRoutedEventArgs const&) {
        g_hover = false;
        if (!g_dragging) g_w.seekThumb.Visibility(Visibility::Collapsed);
    });
    g_w.tokens[5] = g_w.seekHost.PointerPressed([](IInsp const&, PointerRoutedEventArgs const& e) {
        if (g_endTicks <= g_startTicks) return;
        g_w.seekHost.CapturePointer(e.Pointer());
        g_dragging = true;
        g_w.seekThumb.Visibility(Visibility::Visible);
        SetSeekVisual(FracFromEvent(e));
        e.Handled(true);
    });
    g_w.tokens[6] = g_w.seekHost.PointerMoved([](IInsp const&, PointerRoutedEventArgs const& e) {
        if (g_dragging) SetSeekVisual(FracFromEvent(e));
    });
    g_w.tokens[7] = g_w.seekHost.PointerReleased([](IInsp const&, PointerRoutedEventArgs const& e) {
        if (!g_dragging) return;
        double frac = FracFromEvent(e);
        g_dragging = false;
        g_w.seekHost.ReleasePointerCapture(e.Pointer());
        SetSeekVisual(frac);
        g_holdFrac = frac;
        g_holdUntil = GetTickCount64() + 1500;
        DoSeek(frac);
        if (!g_hover) g_w.seekThumb.Visibility(Visibility::Collapsed);
        e.Handled(true);
    });
    g_w.tokens[8] = g_w.seekHost.PointerCaptureLost([](IInsp const&, PointerRoutedEventArgs const&) {
        if (!g_dragging) return;
        g_dragging = false;
        if (!g_hover) g_w.seekThumb.Visibility(Visibility::Collapsed);
    });
    g_w.tokens[9] = g_w.seekHost.PointerCanceled([](IInsp const&, PointerRoutedEventArgs const&) {
        if (!g_dragging) return;
        g_dragging = false;
        if (!g_hover) g_w.seekThumb.Visibility(Visibility::Collapsed);
    });
    g_w.hooked = true;
}

static void RefreshColors(bool light, bool hasArt) {
    auto text = light ? MakeBrush(255, 0x1A, 0x1A, 0x1A) : MakeBrush(255, 255, 255, 255);
    g_w.app.Foreground(text);
    g_w.title.Foreground(text);
    g_w.artist.Foreground(text);
    g_w.glyph.Foreground(text);
    g_w.prev.Foreground(text);
    g_w.next.Foreground(text);
    g_w.seekTrack.Background(light ? MakeBrush(0x33, 0, 0, 0) : MakeBrush(0x33, 255, 255, 255));

    if (hasArt) {
        g_w.tint.Background(light ? MakeBrush(0xB0, 255, 255, 255) : MakeBrush(0x99, 0, 0, 0));
    } else {
        g_w.tint.Background(MakeBrush(0, 0, 0, 0));
        g_w.bg.Background(light ? MakeBrush(255, 0xF3, 0xF3, 0xF3) : MakeBrush(255, 0x2B, 0x2B, 0x2B));
    }
}

// called on the UI thread right after the Music tile has been created
static void Wire(FrameworkElement const& r) {
    Ui w;
    w.app = Get<TextBlock>(r, L"MusicAppName");
    w.title = Get<TextBlock>(r, L"MusicTitle");
    w.artist = Get<TextBlock>(r, L"MusicArtist");
    w.glyph = Get<TextBlock>(r, L"MusicArtGlyph");
    w.art = Get<Border>(r, L"MusicArt");
    w.bg = Get<Border>(r, L"MusicBg");
    w.tint = Get<Border>(r, L"MusicBgTint");
    w.seekTrack = Get<Border>(r, L"MusicSeekTrack");
    w.seekFill = Get<Border>(r, L"MusicSeekFill");
    w.seekHost = Get<Grid>(r, L"MusicSeekHost");
    w.seekThumb = Get<FrameworkElement>(r, L"MusicSeekThumb");
    w.prev = Get<Button>(r, L"MusicPrev");
    w.play = Get<Button>(r, L"MusicPlay");
    w.next = Get<Button>(r, L"MusicNext");
    if (!w.app || !w.title || !w.artist || !w.glyph || !w.art || !w.bg || !w.tint || !w.seekTrack ||
        !w.seekFill || !w.seekHost || !w.seekThumb || !w.prev || !w.play || !w.next) {
        return;
    }

    if (auto controls = Get<Grid>(r, L"MusicControls")) {
        w.app.Visibility(Visibility::Collapsed);
        w.artist.Visibility(Visibility::Collapsed);
        w.title.TextAlignment(TextAlignment::Center);
        using namespace winrt::Windows::UI::Xaml::Media::Animation;
        Storyboard fade;
        DoubleAnimation opacity;
        opacity.To(0.0);
        Duration duration{};
        duration.Type = DurationType::TimeSpan;
        duration.TimeSpan = std::chrono::milliseconds(150);
        opacity.Duration(duration);
        Storyboard::SetTarget(opacity, w.art);
        Storyboard::SetTargetProperty(opacity, L"Opacity");
        fade.Children().Append(opacity);
        auto weakControls = winrt::make_weak(controls);
        fade.Completed([weakControls](auto&&, auto&&) {
            if (auto row = weakControls.get()) row.Visibility(Visibility::Visible);
        });
        r.PointerEntered([fade](auto&&, auto&&) { fade.Begin(); });
        r.PointerExited([fade, weakControls](auto&&, auto&&) {
            fade.Stop();
            if (auto row = weakControls.get()) row.Visibility(Visibility::Collapsed);
        });
    }

    std::lock_guard<std::mutex> l(g_widgetLock);
    g_w = w;
    g_w.valid = true;
    g_w.ownerThread = GetCurrentThreadId();
    g_appliedArtKey.clear();
    g_appliedHasArt = -1;
    g_appliedLight = -1;
    g_dragging = false;
    g_hover = false;
    HookControls();
    Wh_Log(L"Media widget hooked");
}

static void ApplyOnUiThread(std::shared_ptr<MediaState> s) {
    try {
        std::lock_guard<std::mutex> l(g_widgetLock);
        if (!g_w.valid || g_w.ownerThread != GetCurrentThreadId()) return;  // widget lives on another view
        if (!g_w.play.IsLoaded()) return;

        g_w.app.Text(s->hasSession ? winrt::hstring(s->app) : winrt::hstring(L"Music"));
        g_w.title.Text(s->title.empty() ? winrt::hstring(L"Nothing playing")
                                        : winrt::hstring(s->title));
        g_w.artist.Text(winrt::hstring(s->artist));
        g_w.play.Content(winrt::box_value(s->playing ? L"\uE769" : L"\uE768"));

        // seekbar (not while the user is dragging; briefly keep the chosen spot after a seek)
        g_startTicks = s->startTicks;
        g_endTicks = s->endTicks;
        if (!g_dragging) {
            double frac = s->progress / 100.0;
            if (GetTickCount64() < g_holdUntil) frac = g_holdFrac;
            SetSeekVisual(frac);
        }

        // album art + blurred background
        int hasArt = s->art ? 1 : 0;
        if (hasArt) {
            if (g_appliedArtKey != s->artKey) {
                BitmapImage big;
                big.SetSourceAsync(s->art.CloneStream());
                ImageBrush artBrush;
                artBrush.ImageSource(big);
                artBrush.Stretch(Stretch::UniformToFill);
                g_w.art.Background(artBrush);
                g_w.glyph.Visibility(Visibility::Collapsed);

                // tiny decode, stretched across the tile = soft blur
                BitmapImage small;
                small.DecodePixelType(DecodePixelType::Logical);
                small.DecodePixelWidth(24);
                small.SetSourceAsync(s->art.CloneStream());
                ImageBrush bgBrush;
                bgBrush.ImageSource(small);
                bgBrush.Stretch(Stretch::UniformToFill);
                g_w.bg.Background(bgBrush);

                g_appliedArtKey = s->artKey;
            }
        } else if (g_appliedHasArt != 0) {
            g_w.art.Background(MakeBrush(255, 0x4C, 0x4A, 0x48));
            g_w.glyph.Visibility(Visibility::Visible);
            g_appliedArtKey.clear();
        }

        int light = s->light ? 1 : 0;
        if (hasArt != g_appliedHasArt || light != g_appliedLight) {
            RefreshColors(s->light, hasArt != 0);
            g_appliedHasArt = hasArt;
            g_appliedLight = light;
        }
    } catch (...) {
    }
}

static void DispatchToViews(std::shared_ptr<MediaState> st) {
    try {
        for (auto const& view : CoreApplication::Views()) {
            try {
                view.Dispatcher().RunAsync(CoreDispatcherPriority::Low, [st]() { ApplyOnUiThread(st); });
            } catch (...) {
            }
        }
    } catch (...) {
    }
}

static DWORD WINAPI Worker(LPVOID) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }

    {
        GlobalSystemMediaTransportControlsSessionManager mgr{nullptr};
        ArtCache cache;
        while (WaitForSingleObject(g_stopEvent, 0) != WAIT_OBJECT_0) {
            try {
                if (!mgr) mgr = WaitFor(GlobalSystemMediaTransportControlsSessionManager::RequestAsync(), 5);
                DispatchToViews(BuildState(mgr, cache));
            } catch (...) {
            }
            if (WaitForSingleObject(g_stopEvent, 500) == WAIT_OBJECT_0) break;
        }
        {
            std::lock_guard<std::mutex> l(g_sessionLock);
            g_session = nullptr;
        }
    }

    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

static bool Start() {
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
    return g_stopEvent && g_thread;
}

static void Stop() {
    if (g_stopEvent) SetEvent(g_stopEvent);
    if (g_thread) {
        WaitForSingleObject(g_thread, 5000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }
}

}  // namespace mediaw

// ===========================================================================
// Weather widget: Open-Meteo, ipwho.is, Fluent Emoji and Unsplash (no API keys)
// ===========================================================================
namespace weatherw {

using namespace winrt::Windows::Data::Json;
using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::UI::Xaml::Media;
using namespace winrt::Windows::UI::Xaml::Media::Imaging;

using IInsp = winrt::Windows::Foundation::IInspectable;

struct Config {
    std::wstring city;
    bool fahrenheit = false;
    bool europeanAqi = false;
    int refreshMinutes = 15;
};

struct Location {
    double lat = 0;
    double lon = 0;
    std::wstring city;
};

struct WeatherState {
    int version = 0;
    std::wstring temp;
    std::wstring condition;
    std::wstring aqi;
    std::wstring city;
    std::wstring iconUrl;
    std::wstring bgUrl;
};

struct Ui {
    TextBlock temp{nullptr}, condition{nullptr}, aqi{nullptr}, city{nullptr};
    Image icon{nullptr};
    Border bg{nullptr};
    winrt::event_token iconFailed{};
    bool valid = false;
    bool hooked = false;
    DWORD ownerThread = 0;
};

static HANDLE g_stopEvent = nullptr;
static HANDLE g_refreshEvent = nullptr;
static HANDLE g_thread = nullptr;

static std::mutex g_cfgLock;
static Config g_cfg;
static std::atomic<int> g_cfgVersion{0};

static std::mutex g_widgetLock;
static Ui g_w;
static int g_appliedVersion = -1;
static std::wstring g_appliedIcon;
static std::wstring g_appliedBg;

static std::wstring Trim(std::wstring s) {
    auto notSpace = [](wchar_t c) { return !iswspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

static void LoadSettings() {
    Config c;

    PCWSTR city = Wh_GetStringSetting(L"city");
    c.city = Trim(city ? city : L"");
    Wh_FreeStringSetting(city);

    PCWSTR units = Wh_GetStringSetting(L"units");
    c.fahrenheit = units && _wcsicmp(units, L"fahrenheit") == 0;
    Wh_FreeStringSetting(units);

    PCWSTR aqi = Wh_GetStringSetting(L"aqiStandard");
    c.europeanAqi = aqi && _wcsicmp(aqi, L"european") == 0;
    Wh_FreeStringSetting(aqi);

    c.refreshMinutes = std::clamp(Wh_GetIntSetting(L"refreshMinutes"), 5, 180);

    std::lock_guard<std::mutex> l(g_cfgLock);
    g_cfg = c;
    g_cfgVersion++;
}

static Config GetConfig() {
    std::lock_guard<std::mutex> l(g_cfgLock);
    return g_cfg;
}

static const wchar_t* kIconBase = L"https://cdn.jsdelivr.net/gh/microsoft/fluentui-emoji@latest/assets/";

static const wchar_t* kIconSun = L"Sun/3D/sun_3d.png";
static const wchar_t* kIconSunSmallCloud = L"Sun%20behind%20small%20cloud/3D/sun_behind_small_cloud_3d.png";
static const wchar_t* kIconSunCloud = L"Sun%20behind%20cloud/3D/sun_behind_cloud_3d.png";
static const wchar_t* kIconSunRain = L"Sun%20behind%20rain%20cloud/3D/sun_behind_rain_cloud_3d.png";
static const wchar_t* kIconMoon = L"Crescent%20moon/3D/crescent_moon_3d.png";
static const wchar_t* kIconCloud = L"Cloud/3D/cloud_3d.png";
static const wchar_t* kIconFog = L"Fog/3D/fog_3d.png";
static const wchar_t* kIconRain = L"Cloud%20with%20rain/3D/cloud_with_rain_3d.png";
static const wchar_t* kIconSnow = L"Cloud%20with%20snow/3D/cloud_with_snow_3d.png";
static const wchar_t* kIconStorm = L"Cloud%20with%20lightning%20and%20rain/3D/cloud_with_lightning_and_rain_3d.png";

enum Bg { BgClear, BgPartly, BgOvercast, BgRain, BgStorm, BgSnow, BgFog, BgNight };

// Unsplash photos (free to use under the Unsplash License)
static const wchar_t* kBgIds[] = {
    L"photo-1625759910025-16c05c4a7ec2",  // clear day
    L"photo-1754764979352-ed7ce14dc545",  // partly cloudy
    L"photo-1560928863-e140ee0fc733",     // overcast
    L"photo-1560091241-e9794e7409f5",     // rain
    L"photo-1562070268-b473c84732f1",     // storm
    L"photo-1768215241564-cee8a532c772",  // snow
    L"photo-1634391325323-9ae90e52dc3b",  // fog
    L"photo-1435224668334-0f82ec57b605",  // clear night
};

struct Cond {
    const wchar_t* text;
    const wchar_t* icon;
    Bg bg;
};

// WMO weather interpretation codes as used by Open-Meteo
static Cond Describe(int code, bool day) {
    switch (code) {
        case 0: return day ? Cond{L"Clear sky", kIconSun, BgClear} : Cond{L"Clear night", kIconMoon, BgNight};
        case 1: return day ? Cond{L"Mainly clear", kIconSunSmallCloud, BgClear} : Cond{L"Mainly clear", kIconMoon, BgNight};
        case 2: return day ? Cond{L"Partly cloudy", kIconSunCloud, BgPartly} : Cond{L"Partly cloudy", kIconCloud, BgNight};
        case 3: return {L"Overcast", kIconCloud, BgOvercast};
        case 45: case 48: return {L"Fog", kIconFog, BgFog};
        case 51: return {L"Light drizzle", kIconRain, BgRain};
        case 53: return {L"Drizzle", kIconRain, BgRain};
        case 55: return {L"Dense drizzle", kIconRain, BgRain};
        case 56: case 57: return {L"Freezing drizzle", kIconRain, BgRain};
        case 61: return {L"Light rain", kIconRain, BgRain};
        case 63: return {L"Rain", kIconRain, BgRain};
        case 65: return {L"Heavy rain", kIconRain, BgRain};
        case 66: case 67: return {L"Freezing rain", kIconRain, BgRain};
        case 71: return {L"Light snow", kIconSnow, BgSnow};
        case 73: return {L"Snow", kIconSnow, BgSnow};
        case 75: return {L"Heavy snow", kIconSnow, BgSnow};
        case 77: return {L"Snow grains", kIconSnow, BgSnow};
        case 80: return {L"Light showers", day ? kIconSunRain : kIconRain, BgRain};
        case 81: return {L"Showers", day ? kIconSunRain : kIconRain, BgRain};
        case 82: return {L"Heavy showers", day ? kIconSunRain : kIconRain, BgRain};
        case 85: case 86: return {L"Snow showers", kIconSnow, BgSnow};
        case 95: return {L"Thunderstorm", kIconStorm, BgStorm};
        case 96: case 99: return {L"Hailstorm", kIconStorm, BgStorm};
        default: return {L"Unknown", kIconCloud, BgOvercast};
    }
}

static std::wstring IconUrl(const wchar_t* path) {
    return std::wstring(kIconBase) + path;
}

static std::wstring BgUrl(Bg bg) {
    return std::wstring(L"https://images.unsplash.com/") + kBgIds[bg] +
           L"?fm=jpg&q=60&w=400&auto=format&fit=crop";
}

static std::wstring AqiLabel(double v, bool european) {
    if (european) {
        if (v <= 20) return L"Good";
        if (v <= 40) return L"Fair";
        if (v <= 60) return L"Moderate";
        if (v <= 80) return L"Poor";
        if (v <= 100) return L"Very poor";
        return L"Extreme";
    }
    if (v <= 50) return L"Good";
    if (v <= 100) return L"Moderate";
    if (v <= 150) return L"Poor";  // unhealthy for sensitive groups
    if (v <= 200) return L"Unhealthy";
    if (v <= 300) return L"Severe";
    return L"Hazardous";
}

struct WinHttpHandle {
    HINTERNET h = nullptr;
    WinHttpHandle() = default;
    explicit WinHttpHandle(HINTERNET handle) : h(handle) {}
    WinHttpHandle(WinHttpHandle const&) = delete;
    WinHttpHandle& operator=(WinHttpHandle const&) = delete;
    ~WinHttpHandle() {
        if (h) WinHttpCloseHandle(h);
    }
};

[[noreturn]] static void ThrowWinHttp(const wchar_t* step) {
    DWORD err = GetLastError();
    throw winrt::hresult_error(
        HRESULT_FROM_WIN32(err),
        winrt::hstring(std::wstring(step) + L" failed (error " + std::to_wstring(err) + L")"));
}

static std::string HttpGetBytes(std::wstring const& url, size_t limit) {
    wchar_t host[256] = {};
    wchar_t path[1024] = {};
    wchar_t extra[2048] = {};
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = ARRAYSIZE(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = ARRAYSIZE(path);
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = ARRAYSIZE(extra);
    if (!WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &uc)) ThrowWinHttp(L"WinHttpCrackUrl");

    WinHttpHandle session(WinHttpOpen(L"StartMenuWeatherWidget/0.1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                      WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.h) ThrowWinHttp(L"WinHttpOpen");
    WinHttpSetTimeouts(session.h, 10000, 10000, 10000, 10000);

    WinHttpHandle connect(WinHttpConnect(session.h, host, uc.nPort, 0));
    if (!connect.h) ThrowWinHttp(L"WinHttpConnect");

    std::wstring target = std::wstring(path) + extra;
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    WinHttpHandle req(WinHttpOpenRequest(connect.h, L"GET", target.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
    if (!req.h) ThrowWinHttp(L"WinHttpOpenRequest");

    if (!WinHttpSendRequest(req.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
        ThrowWinHttp(L"WinHttpSendRequest");
    if (!WinHttpReceiveResponse(req.h, nullptr)) ThrowWinHttp(L"WinHttpReceiveResponse");

    DWORD status = 0, sz = sizeof(status);
    if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX))
        ThrowWinHttp(L"WinHttpQueryHeaders");
    if (status != 200) {
        throw winrt::hresult_error(E_FAIL, winrt::hstring(L"HTTP status " + std::to_wstring(status)));
    }

    std::string body;
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req.h, &avail)) ThrowWinHttp(L"WinHttpQueryDataAvailable");
        if (avail == 0) break;
        size_t old = body.size();
        body.resize(old + avail);
        DWORD read = 0;
        if (!WinHttpReadData(req.h, &body[old], avail, &read)) ThrowWinHttp(L"WinHttpReadData");
        body.resize(old + read);
        if (body.size() > limit) throw winrt::hresult_error(E_FAIL, L"Response too large");
    }

    return body;
}

static std::wstring HttpGetString(std::wstring const& url) {
    auto body = HttpGetBytes(url, 4 * 1024 * 1024);
    if (body.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, body.data(), (int)body.size(), nullptr, 0);
    std::wstring out(n > 0 ? n : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, body.data(), (int)body.size(), out.data(), n);
    return out;
}

static JsonObject GetJson(std::wstring const& url) {
    Wh_Log(L"GET %s", url.c_str());
    std::wstring text = HttpGetString(url);
    Wh_Log(L"Response (%d chars): %s", (int)text.size(), text.substr(0, 150).c_str());
    return JsonObject::Parse(winrt::hstring(text));
}

static bool TryNumber(JsonObject const& o, const wchar_t* key, double& out) {
    if (!o.HasKey(key)) return false;
    auto v = o.GetNamedValue(key);
    if (v.ValueType() != JsonValueType::Number) return false;
    out = v.GetNumber();
    return true;
}

static Location ResolveLocation(Config const& cfg) {
    Location loc;
    if (!cfg.city.empty()) {
        std::wstring url =
            L"https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=" +
            std::wstring(Uri::EscapeComponent(winrt::hstring(cfg.city)));
        auto json = GetJson(url);
        if (!json.HasKey(L"results")) {
            throw winrt::hresult_error(E_FAIL, L"City not found");
        }
        auto r = json.GetNamedArray(L"results").GetObjectAt(0);
        loc.lat = r.GetNamedNumber(L"latitude");
        loc.lon = r.GetNamedNumber(L"longitude");
        loc.city = std::wstring(std::wstring_view(r.GetNamedString(L"name", L"")));
    } else {
        auto json = GetJson(L"https://ipwho.is/?fields=success,city,latitude,longitude");
        if (!json.GetNamedBoolean(L"success", false)) {
            throw winrt::hresult_error(E_FAIL, L"IP lookup failed");
        }
        loc.lat = json.GetNamedNumber(L"latitude");
        loc.lon = json.GetNamedNumber(L"longitude");
        loc.city = std::wstring(std::wstring_view(json.GetNamedString(L"city", L"")));
    }
    if (loc.city.empty()) loc.city = L"Local";
    Wh_Log(L"Location resolved: %s", loc.city.c_str());
    return loc;
}

static std::shared_ptr<WeatherState> FetchWeather(Location const& loc, Config const& cfg, int version) {
    auto st = std::make_shared<WeatherState>();
    st->version = version;
    st->city = loc.city;

    std::wstring coords = L"&latitude=" + std::to_wstring(loc.lat) + L"&longitude=" + std::to_wstring(loc.lon);

    // Weather
    std::wstring wurl =
        L"https://api.open-meteo.com/v1/forecast?current=temperature_2m,weather_code,is_day&temperature_unit=" +
        std::wstring(cfg.fahrenheit ? L"fahrenheit" : L"celsius") + coords;
    auto w = GetJson(wurl).GetNamedObject(L"current");
    double temp = 0, code = 3, isDay = 1;
    if (!TryNumber(w, L"temperature_2m", temp)) throw winrt::hresult_error(E_FAIL, L"No temperature in response");
    TryNumber(w, L"weather_code", code);
    TryNumber(w, L"is_day", isDay);

    st->temp = std::to_wstring(std::lround(temp)) + L"\u00B0" + (cfg.fahrenheit ? L"F" : L"C");
    Cond c = Describe((int)code, isDay != 0);
    st->condition = c.text;
    st->iconUrl = IconUrl(c.icon);
    st->bgUrl = BgUrl(c.bg);

    // Air quality (optional, may be unavailable for some places)
    st->aqi = L"AQI --";
    try {
        const wchar_t* field = cfg.europeanAqi ? L"european_aqi" : L"us_aqi";
        std::wstring aurl = std::wstring(L"https://air-quality-api.open-meteo.com/v1/air-quality?current=") + field + coords;
        auto a = GetJson(aurl).GetNamedObject(L"current");
        double aqi = 0;
        if (TryNumber(a, field, aqi)) {
            st->aqi = L"AQI " + std::to_wstring(std::lround(aqi)) + L" (" + AqiLabel(aqi, cfg.europeanAqi) + L")";
        }
    } catch (...) {
        Wh_Log(L"Air quality request failed");
    }
    return st;
}

static std::shared_ptr<WeatherState> ErrorState(Config const& cfg, int version) {
    auto st = std::make_shared<WeatherState>();
    Cond c = Describe(3, true);
    st->version = version;
    st->temp = L"--";
    st->condition = L"Weather unavailable";
    st->aqi = L"AQI --";
    st->city = cfg.city.empty() ? L"Local" : cfg.city;
    st->iconUrl = IconUrl(c.icon);
    st->bgUrl = BgUrl(c.bg);
    return st;
}

// called on the UI thread right after the Weather tile has been created
static void Wire(FrameworkElement const& r) {
    Ui w;
    w.temp = Get<TextBlock>(r, L"WeatherTemp");
    w.condition = Get<TextBlock>(r, L"WeatherCondition");
    w.aqi = Get<TextBlock>(r, L"WeatherAqi");
    w.city = Get<TextBlock>(r, L"WeatherCity");
    w.icon = Get<Image>(r, L"WeatherIcon");
    w.bg = Get<Border>(r, L"WeatherBg");
    if (!w.temp || !w.condition || !w.aqi || !w.city || !w.icon || !w.bg) return;

    std::lock_guard<std::mutex> l(g_widgetLock);
    g_w = w;
    g_w.valid = true;
    g_w.ownerThread = GetCurrentThreadId();
    g_appliedVersion = -1;
    g_appliedIcon.clear();
    g_appliedBg.clear();
    g_w.iconFailed = g_w.icon.ImageFailed([](IInsp const&, ExceptionRoutedEventArgs const&) {
        Wh_Log(L"Weather icon failed to load: %s", g_appliedIcon.c_str());
    });
    g_w.hooked = true;
    Wh_Log(L"Weather widget hooked");
}

static void ApplyOnUiThread(std::shared_ptr<WeatherState> s) {
    try {
        std::lock_guard<std::mutex> l(g_widgetLock);
        if (!g_w.valid || g_w.ownerThread != GetCurrentThreadId()) return;  // widget lives on another view
        if (!g_w.temp.IsLoaded()) return;

        if (g_appliedVersion == s->version) return;

        g_w.temp.Text(winrt::hstring(s->temp));
        g_w.condition.Text(winrt::hstring(s->condition));
        g_w.aqi.Text(winrt::hstring(s->aqi));
        g_w.city.Text(winrt::hstring(s->city));

        if (g_appliedIcon != s->iconUrl) {
            g_w.icon.Source(BitmapImage(Uri(winrt::hstring(s->iconUrl))));
            g_appliedIcon = s->iconUrl;
        }
        if (g_appliedBg != s->bgUrl) {
            ImageBrush brush;
            brush.ImageSource(BitmapImage(Uri(winrt::hstring(s->bgUrl))));
            brush.Stretch(Stretch::UniformToFill);
            g_w.bg.Background(brush);
            g_appliedBg = s->bgUrl;
        }
        g_appliedVersion = s->version;
    } catch (...) {
    }
}

static void DispatchToViews(std::shared_ptr<WeatherState> st) {
    try {
        for (auto const& view : CoreApplication::Views()) {
            try {
                view.Dispatcher().RunAsync(CoreDispatcherPriority::Low, [st]() { ApplyOnUiThread(st); });
            } catch (...) {
            }
        }
    } catch (...) {
    }
}

static DWORD WINAPI Worker(LPVOID) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }

    {
        Location loc;
        bool haveLoc = false;
        int locCfgVersion = -1;
        ULONGLONG locTime = 0;
        ULONGLONG nextRefresh = 0;
        int version = 0;
        std::shared_ptr<WeatherState> last;
        HANDLE waits[2] = {g_stopEvent, g_refreshEvent};

        for (;;) {
            ULONGLONG now = GetTickCount64();
            Config cfg = GetConfig();
            int cfgVer = g_cfgVersion.load();

            if (now >= nextRefresh) {
                try {
                    if (!haveLoc || cfgVer != locCfgVersion || now - locTime > 6ULL * 3600 * 1000) {
                        loc = ResolveLocation(cfg);
                        haveLoc = true;
                        locCfgVersion = cfgVer;
                        locTime = now;
                    }
                    last = FetchWeather(loc, cfg, ++version);
                    nextRefresh = now + (ULONGLONG)cfg.refreshMinutes * 60 * 1000;
                    Wh_Log(L"Weather updated: %s, %s", last->temp.c_str(), last->condition.c_str());
                } catch (winrt::hresult_error const& e) {
                    Wh_Log(L"Weather refresh failed: 0x%08X %s", (unsigned)e.code().value, e.message().c_str());
                    nextRefresh = now + 60 * 1000;
                    if (!last) last = ErrorState(cfg, ++version);
                } catch (...) {
                    Wh_Log(L"Weather refresh failed");
                    nextRefresh = now + 60 * 1000;
                    if (!last) last = ErrorState(cfg, ++version);
                }
            }

            if (last) DispatchToViews(last);

            DWORD w = WaitForMultipleObjects(2, waits, FALSE, 5000);
            if (w == WAIT_OBJECT_0) break;                 // stop
            if (w == WAIT_OBJECT_0 + 1) nextRefresh = 0;   // settings changed: refresh now
        }
    }

    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

static bool Start() {
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_refreshEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
    return g_stopEvent && g_refreshEvent && g_thread;
}

static void SettingsChanged() {
    LoadSettings();
    if (g_refreshEvent) SetEvent(g_refreshEvent);
}

static void Stop() {
    if (g_stopEvent) SetEvent(g_stopEvent);
    if (g_thread) {
        WaitForSingleObject(g_thread, 5000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_refreshEvent) {
        CloseHandle(g_refreshEvent);
        g_refreshEvent = nullptr;
    }
    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }
}

}  // namespace weatherw


// ===========================================================================
// Card host: shows a REAL Windows widget (Phone Link by default) inside a tile.
// The mod registers as a widget host with the Windows widget service, creates the
// widget, reads its Adaptive Card template + data, expands the template and draws
// the card. The picker uses definition IDs from the installed widget catalog.
// ===========================================================================

namespace cardhost {

using namespace winrt::Windows::Data::Json;
using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Storage::Streams;
using namespace winrt::Windows::UI::Xaml::Media;
using namespace winrt::Windows::UI::Xaml::Media::Imaging;

// the Foundation using-directive also exposes winrt's IUnknown/IInspectable, so name the COM ones explicitly
using ComUnknown = ::IUnknown;
using ComInspectable = ::IInspectable;

// ---- which widget to show ----
static const wchar_t* kHostId = L"6E1F3B52-7A0D-4B8C-9C3E-5D2A8F4B1C70";   // identifies this mod to the widget service
static const wchar_t* kCustomizeVerb = L"widgetmod:customize";   // internal marker for the pencil button

// ---- ids from Microsoft.Windows.Widgets.winmd / the Widgets Platform Runtime manifest ----
static const GUID kIidIUnknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const GUID kIidIInspectable = {0xAF86E2E0, 0xB12D, 0x4C6A, {0x9C, 0x5A, 0xD7, 0xAA, 0x65, 0x10, 0x1E, 0x90}};
static const GUID kIidAsyncInfo = {0x00000036, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const GUID kClsidHostMgr = {0x297FDBDE, 0x595D, 0x4083, {0x82, 0xB1, 0x76, 0x8B, 0xEE, 0x65, 0xF6, 0xC9}};
static const GUID kIidHost = {0x0EC56173, 0xFD86, 0x474F, {0xA1, 0xA0, 0x08, 0x3E, 0xD2, 0x26, 0x86, 0x57}};
static const GUID kIidHostContext = {0x36617BAA, 0xEDDE, 0x5EB0, {0x9E, 0x3C, 0x5B, 0xCE, 0x4F, 0xDD, 0xD3, 0x7A}};
static const GUID kClsidCatalog = {0x3E11DF0F, 0x42EB, 0x4747, {0x9A, 0x35, 0x80, 0x2D, 0x98, 0xB5, 0xBC, 0xF0}};
static const GUID kIidWidgetDefinition2 = {0x13EC5965, 0xBECB, 0x57DE, {0xBF, 0x5A, 0xFD, 0x9B, 0x1C, 0xD4, 0xB6, 0x85}};
static const GUID kIidWidget2 = {0x8280D0EA, 0xD8A5, 0x5938, {0xA1, 0x56, 0xCA, 0x37, 0xFB, 0x59, 0x21, 0xAC}};

// ---- hand-written ABI (vtable order = metadata order in the winmd) ----
struct IWidgetProviderDefinitionABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DisplayName(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Icon(void** value) = 0;
};
struct IWidgetCapabilityABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Size(INT32* value) = 0;   // 0 small, 1 medium, 2 large
};
struct IWidgetThemeResourcesABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Icon(void** value) = 0;
};
struct IWidgetDefinitionABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ProviderDefinition(IWidgetProviderDefinitionABI** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DisplayTitle(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Description(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AllowMultiple(unsigned char* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWidgetCapabilities(UINT32* count, IWidgetCapabilityABI*** items) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetThemeResource(INT32 theme, IWidgetThemeResourcesABI** resources) = 0;
};
struct IWidgetCatalogABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetWidgetDefinitions(UINT32* count, void*** items) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProviderDefinitions(UINT32* count, void*** items) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWidgetDefinition(HSTRING id, IWidgetDefinitionABI** value) = 0;
};
struct IWidgetDefinition2ABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_AdditionalInfoUri(void** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsCustomizable(unsigned char* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Type(INT32* value) = 0;   // 0 native card, 1 web based
};
struct IWidget2ABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE NotifyCustomizationRequestedAsync(void** op) = 0;
};
struct IWidgetABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DefinitionId(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_TemplateLastUpdated(INT64* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DataLastUpdated(INT64* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCardTemplateAsync(void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCardDataAsync(void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCustomStateAsync(void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSizeAsync(void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE NotifyActionInvokedAsync(HSTRING verb, HSTRING data, void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE DeleteAsync(void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCustomStateAsync(HSTRING state, void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetSizeAsync(INT32 size, void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_WidgetUpdated(ComUnknown* handler, INT64* token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_WidgetUpdated(INT64 token) = 0;
};
struct IWidgetHostContextABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(HSTRING* value) = 0;
};
struct IWidgetHostABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_HostContext(IWidgetHostContextABI** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_HostContext(IWidgetHostContextABI* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateWidgetAsync(HSTRING id, INT32 size, void** op) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWidget(HSTRING id, IWidgetABI** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWidgets(UINT32* count, IWidgetABI*** items) = 0;
};
struct IAsyncInfoABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Status(INT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ErrorCode(HRESULT* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE Cancel() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};
struct IAsyncOpABI : ComInspectable {   // IAsyncOperation<T>: put_Completed, get_Completed, GetResults
    virtual HRESULT STDMETHODCALLTYPE put_Completed(void* handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(void** handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(void* result) = 0;
};

// our side of the host registration: an object that tells the service who we are
struct HostContextObj final : IWidgetHostContextABI {
    volatile LONG ref = 1;
    HSTRING id = nullptr;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) {
        if (!ppv) return E_POINTER;
        if (IsEqualGUID(riid, kIidIUnknown) || IsEqualGUID(riid, kIidIInspectable) || IsEqualGUID(riid, kIidHostContext)) {
            *ppv = static_cast<IWidgetHostContextABI*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return (ULONG)InterlockedIncrement(&ref); }
    ULONG STDMETHODCALLTYPE Release() {
        ULONG r = (ULONG)InterlockedDecrement(&ref);
        if (r == 0) {
            if (id) WindowsDeleteString(id);
            delete this;
        }
        return r;
    }
    HRESULT STDMETHODCALLTYPE GetIids(ULONG* count, IID** iids) {
        *count = 1;
        *iids = (IID*)CoTaskMemAlloc(sizeof(IID));
        if (!*iids) return E_OUTOFMEMORY;
        (*iids)[0] = kIidHostContext;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetRuntimeClassName(HSTRING* name) {
        const wchar_t* n = L"Microsoft.Windows.Widgets.Hosts.WidgetHostContext";
        return WindowsCreateString(n, (UINT32)wcslen(n), name);
    }
    HRESULT STDMETHODCALLTYPE GetTrustLevel(::TrustLevel* level) {
        *level = ::BaseTrust;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Id(HSTRING* value) { return WindowsDuplicateString(id, value); }
};

static HSTRING MakeHs(const wchar_t* s) {
    HSTRING h = nullptr;
    WindowsCreateString(s, (UINT32)wcslen(s), &h);
    return h;
}
static std::wstring HStr(HSTRING h) {
    UINT32 n = 0;
    const wchar_t* p = h ? WindowsGetStringRawBuffer(h, &n) : nullptr;
    return p ? std::wstring(p, n) : std::wstring();
}

static void LogChunks(const wchar_t* label, const std::wstring& s) {
    Wh_Log(L"CardHost: %s (%u chars)", label, (unsigned)s.size());
    for (size_t i = 0; i < s.size(); i += 700) Wh_Log(L"CardHost:   %s", s.substr(i, 700).c_str());
}

// ---- card template engine: ${expression}, $data, $when, $index ----

struct Val {
    enum Kind { Null, Bool, Num, Str, Json };
    Kind k = Null;
    bool b = false;
    double n = 0;
    std::wstring s;
    IJsonValue j{nullptr};
};

struct Scope {
    IJsonValue root{nullptr};
    IJsonValue data{nullptr};
    IJsonValue host{nullptr};   // $host: hostTheme, widgetSize
    int index = -1;
};

static std::wstring LowerW(std::wstring s) {
    for (auto& c : s) c = (wchar_t)towlower(c);
    return s;
}

static std::wstring FormatNum(double n) {
    wchar_t b[64];
    if (n == std::floor(n) && std::fabs(n) < 1e15) swprintf_s(b, L"%.0f", n);
    else swprintf_s(b, L"%g", n);
    return b;
}

static Val MakeBool(bool v) { Val r; r.k = Val::Bool; r.b = v; return r; }
static Val MakeNum(double v) { Val r; r.k = Val::Num; r.n = v; return r; }
static Val MakeStr(const std::wstring& v) { Val r; r.k = Val::Str; r.s = v; return r; }

static Val FromJson(IJsonValue const& v) {
    Val r;
    if (!v) return r;
    switch (v.ValueType()) {
        case JsonValueType::Boolean: r.k = Val::Bool; r.b = v.GetBoolean(); break;
        case JsonValueType::Number: r.k = Val::Num; r.n = v.GetNumber(); break;
        case JsonValueType::String: r.k = Val::Str; r.s = v.GetString().c_str(); break;
        case JsonValueType::Array:
        case JsonValueType::Object: r.k = Val::Json; r.j = v; break;
        default: break;
    }
    return r;
}

static IJsonValue ToJson(Val const& v) {
    switch (v.k) {
        case Val::Bool: return JsonValue::CreateBooleanValue(v.b);
        case Val::Num: return JsonValue::CreateNumberValue(v.n);
        case Val::Str: return JsonValue::CreateStringValue(winrt::hstring(v.s));
        case Val::Json: return v.j;
        default: return JsonValue::CreateNullValue();
    }
}

static bool Truthy(Val const& v) {
    switch (v.k) {
        case Val::Bool: return v.b;
        case Val::Num: return v.n != 0;
        case Val::Str: return !v.s.empty() && LowerW(v.s) != L"false";
        case Val::Json: return true;
        default: return false;
    }
}

static std::wstring ToStr(Val const& v) {
    switch (v.k) {
        case Val::Bool: return v.b ? L"true" : L"false";
        case Val::Num: return FormatNum(v.n);
        case Val::Str: return v.s;
        case Val::Json: return v.j ? std::wstring(v.j.Stringify().c_str()) : std::wstring();
        default: return L"";
    }
}

static double ToNum(Val const& v) {
    switch (v.k) {
        case Val::Num: return v.n;
        case Val::Bool: return v.b ? 1 : 0;
        case Val::Str: return wcstod(v.s.c_str(), nullptr);
        default: return 0;
    }
}

static bool ValEq(Val const& a, Val const& b) {
    if (a.k == Val::Null || b.k == Val::Null) return a.k == b.k;
    if (a.k == Val::Num && b.k == Val::Num) return a.n == b.n;
    if (a.k == Val::Bool && b.k == Val::Bool) return a.b == b.b;
    return ToStr(a) == ToStr(b);
}

static Val Prop(Val const& base, const std::wstring& name) {
    if (base.k != Val::Json || !base.j) return Val{};
    try {
        if (base.j.ValueType() == JsonValueType::Object) {
            JsonObject o = base.j.GetObject();
            if (o.HasKey(winrt::hstring(name))) return FromJson(o.GetNamedValue(winrt::hstring(name)));
            std::wstring ln = LowerW(name);   // widget templates and data often differ in letter case
            for (auto const& kv : o) {
                if (LowerW(std::wstring(kv.Key().c_str())) == ln) return FromJson(kv.Value());
            }
        } else if (base.j.ValueType() == JsonValueType::Array && name == L"length") {
            return MakeNum((double)base.j.GetArray().Size());
        }
    } catch (...) {
    }
    return Val{};
}

static Val IndexVal(Val const& base, Val const& idx) {
    if (base.k != Val::Json || !base.j) return Val{};
    try {
        if (base.j.ValueType() == JsonValueType::Array && idx.k == Val::Num) {
            JsonArray a = base.j.GetArray();
            int i = (int)idx.n;
            if (i >= 0 && i < (int)a.Size()) return FromJson(a.GetAt((uint32_t)i));
        } else if (base.j.ValueType() == JsonValueType::Object) {
            return Prop(base, ToStr(idx));
        }
    } catch (...) {
    }
    return Val{};
}

static Val ResolveIdent(const std::wstring& n, Scope const& sc) {
    if (n == L"$root") return FromJson(sc.root);
    if (n == L"$host") return FromJson(sc.host);
    if (n == L"$data") return FromJson(sc.data);
    if (n == L"$index") return MakeNum(sc.index);
    Val d = Prop(FromJson(sc.data), n);
    if (d.k != Val::Null) return d;
    return Prop(FromJson(sc.root), n);
}

static Val CallFn(const std::wstring& nameIn, std::vector<Val> const& a) {
    std::wstring n = LowerW(nameIn);
    auto arg = [&](size_t i) -> Val { return i < a.size() ? a[i] : Val{}; };
    if (n == L"if") return Truthy(arg(0)) ? arg(1) : arg(2);
    if (n == L"equals") return MakeBool(ValEq(arg(0), arg(1)));
    if (n == L"not") return MakeBool(!Truthy(arg(0)));
    if (n == L"and") {
        for (auto const& v : a) if (!Truthy(v)) return MakeBool(false);
        return MakeBool(true);
    }
    if (n == L"or") {
        for (auto const& v : a) if (Truthy(v)) return MakeBool(true);
        return MakeBool(false);
    }
    if (n == L"greater") return MakeBool(ToNum(arg(0)) > ToNum(arg(1)));
    if (n == L"greaterorequals") return MakeBool(ToNum(arg(0)) >= ToNum(arg(1)));
    if (n == L"less") return MakeBool(ToNum(arg(0)) < ToNum(arg(1)));
    if (n == L"lessorequals") return MakeBool(ToNum(arg(0)) <= ToNum(arg(1)));
    if (n == L"count" || n == L"length") {
        Val v = arg(0);
        if (v.k == Val::Json && v.j) {
            if (v.j.ValueType() == JsonValueType::Array) return MakeNum((double)v.j.GetArray().Size());
            if (v.j.ValueType() == JsonValueType::Object) return MakeNum((double)v.j.GetObject().Size());
        }
        if (v.k == Val::Str) return MakeNum((double)v.s.size());
        return MakeNum(0);
    }
    if (n == L"string") return MakeStr(ToStr(arg(0)));
    if (n == L"int") return MakeNum(std::trunc(ToNum(arg(0))));
    if (n == L"float") return MakeNum(ToNum(arg(0)));
    if (n == L"bool") return MakeBool(Truthy(arg(0)));
    if (n == L"empty") return MakeBool(!Truthy(arg(0)));
    if (n == L"exists") return MakeBool(arg(0).k != Val::Null);
    if (n == L"toupper") {
        std::wstring s = ToStr(arg(0));
        for (auto& c : s) c = (wchar_t)towupper(c);
        return MakeStr(s);
    }
    if (n == L"tolower") return MakeStr(LowerW(ToStr(arg(0))));
    if (n == L"trim") {
        std::wstring s = ToStr(arg(0));
        size_t b = 0, e = s.size();
        while (b < e && iswspace(s[b])) b++;
        while (e > b && iswspace(s[e - 1])) e--;
        return MakeStr(s.substr(b, e - b));
    }
    if (n == L"concat") {
        std::wstring s;
        for (auto const& v : a) s += ToStr(v);
        return MakeStr(s);
    }
    if (n == L"substring") {
        std::wstring s = ToStr(arg(0));
        int st = (int)ToNum(arg(1));
        int len = a.size() > 2 ? (int)ToNum(arg(2)) : (int)s.size();
        if (st < 0) st = 0;
        if (st > (int)s.size()) st = (int)s.size();
        if (len < 0) len = 0;
        return MakeStr(s.substr((size_t)st, (size_t)len));
    }
    if (n == L"indexof") {
        size_t pos = ToStr(arg(0)).find(ToStr(arg(1)));
        return MakeNum(pos == std::wstring::npos ? -1.0 : (double)pos);
    }
    if (n == L"replace") {
        std::wstring s = ToStr(arg(0)), from = ToStr(arg(1)), to = ToStr(arg(2));
        if (!from.empty()) {
            size_t pos = 0;
            while ((pos = s.find(from, pos)) != std::wstring::npos) {
                s.replace(pos, from.size(), to);
                pos += to.size();
            }
        }
        return MakeStr(s);
    }
    if (n == L"formatnumber") {
        wchar_t b[64];
        int dec = (int)ToNum(arg(1));
        if (dec < 0) dec = 0;
        if (dec > 10) dec = 10;
        swprintf_s(b, L"%.*f", dec, ToNum(arg(0)));
        return MakeStr(b);
    }
    if (n == L"formatdatetime") return MakeStr(ToStr(arg(0)));   // not supported: returns the text unchanged
    if (n == L"json") {
        std::wstring s = ToStr(arg(0));
        JsonObject parsed;
        if (JsonObject::TryParse(winrt::hstring(s), parsed)) return FromJson(parsed);
        return Val{};
    }
    Wh_Log(L"CardHost: unsupported template function %s", nameIn.c_str());
    return Val{};
}

static size_t FindClose(const std::wstring& s, size_t from);

struct Parser {
    const std::wstring& s;
    Scope const& sc;
    size_t p = 0;
    Parser(const std::wstring& str, Scope const& scope) : s(str), sc(scope) {}

    void Ws() { while (p < s.size() && iswspace(s[p])) p++; }
    bool Take(const wchar_t* t) {
        Ws();
        size_t n = wcslen(t);
        if (s.compare(p, n, t) == 0) {
            p += n;
            return true;
        }
        return false;
    }
    std::wstring Ident() {
        size_t st = p;
        while (p < s.size() && (iswalnum(s[p]) || s[p] == L'_' || s[p] == L'$')) p++;
        return s.substr(st, p - st);
    }

    Val Expr() { return Ternary(); }

    Val Ternary() {
        Val c = Or();
        Ws();
        if (p < s.size() && s[p] == L'?') {
            p++;
            Val a = Ternary();
            Ws();
            if (p < s.size() && s[p] == L':') p++;
            Val b = Ternary();
            return Truthy(c) ? a : b;
        }
        return c;
    }
    Val Or() {
        Val l = And();
        while (Take(L"||")) {
            Val r = And();
            l = MakeBool(Truthy(l) || Truthy(r));
        }
        return l;
    }
    Val And() {
        Val l = Eq();
        while (Take(L"&&")) {
            Val r = Eq();
            l = MakeBool(Truthy(l) && Truthy(r));
        }
        return l;
    }
    Val Eq() {
        Val l = Rel();
        for (;;) {
            if (Take(L"==")) { Val r = Rel(); l = MakeBool(ValEq(l, r)); }
            else if (Take(L"!=")) { Val r = Rel(); l = MakeBool(!ValEq(l, r)); }
            else break;
        }
        return l;
    }
    Val Rel() {
        Val l = Add();
        for (;;) {
            if (Take(L"<=")) { Val r = Add(); l = MakeBool(ToNum(l) <= ToNum(r)); }
            else if (Take(L">=")) { Val r = Add(); l = MakeBool(ToNum(l) >= ToNum(r)); }
            else if (Take(L"<")) { Val r = Add(); l = MakeBool(ToNum(l) < ToNum(r)); }
            else if (Take(L">")) { Val r = Add(); l = MakeBool(ToNum(l) > ToNum(r)); }
            else break;
        }
        return l;
    }
    Val Add() {
        Val l = Mul();
        for (;;) {
            if (Take(L"+")) {
                Val r = Mul();
                if (l.k == Val::Str || r.k == Val::Str) l = MakeStr(ToStr(l) + ToStr(r));
                else l = MakeNum(ToNum(l) + ToNum(r));
            } else if (Take(L"-")) {
                Val r = Mul();
                l = MakeNum(ToNum(l) - ToNum(r));
            } else break;
        }
        return l;
    }
    Val Mul() {
        Val l = Unary();
        for (;;) {
            if (Take(L"*")) { Val r = Unary(); l = MakeNum(ToNum(l) * ToNum(r)); }
            else if (Take(L"/")) { Val r = Unary(); double d = ToNum(r); l = MakeNum(d == 0 ? 0 : ToNum(l) / d); }
            else if (Take(L"%")) { Val r = Unary(); double d = ToNum(r); l = MakeNum(d == 0 ? 0 : std::fmod(ToNum(l), d)); }
            else break;
        }
        return l;
    }
    Val Unary() {
        if (Take(L"!")) return MakeBool(!Truthy(Unary()));
        if (Take(L"-")) return MakeNum(-ToNum(Unary()));
        return Postfix();
    }
    Val Postfix() {
        Val v = Primary();
        for (;;) {
            Ws();
            if (p + 1 < s.size() && s[p] == L'.' && (iswalpha(s[p + 1]) || s[p + 1] == L'_' || s[p + 1] == L'$')) {
                p++;
                std::wstring id = Ident();
                v = Prop(v, id);
            } else if (p < s.size() && s[p] == L'[') {
                p++;
                Val i = Expr();
                Ws();
                if (p < s.size() && s[p] == L']') p++;
                v = IndexVal(v, i);
            } else break;
        }
        return v;
    }
    Val Primary() {
        Ws();
        if (p >= s.size()) return Val{};
        wchar_t c = s[p];
        if (c == L'{') {
            size_t end = FindClose(s, p + 1);
            JsonObject object;
            if (end != std::wstring::npos && JsonObject::TryParse(s.substr(p, end - p + 1), object)) {
                p = end + 1;
                return FromJson(object);
            }
        }
        if (c == L'(') {
            p++;
            Val v = Expr();
            Ws();
            if (p < s.size() && s[p] == L')') p++;
            return v;
        }
        if (c == L'\'' || c == L'"') {
            wchar_t q = c;
            p++;
            std::wstring out;
            while (p < s.size() && s[p] != q) {
                if (s[p] == L'\\' && p + 1 < s.size()) p++;
                out += s[p++];
            }
            if (p < s.size()) p++;
            return MakeStr(out);
        }
        if (iswdigit(c)) {
            wchar_t* end = nullptr;
            double v = wcstod(s.c_str() + p, &end);
            p = (size_t)(end - s.c_str());
            return MakeNum(v);
        }
        if (iswalpha(c) || c == L'_' || c == L'$') {
            std::wstring id = Ident();
            Ws();
            if (p < s.size() && s[p] == L'(') {
                p++;
                std::vector<Val> args;
                Ws();
                if (p < s.size() && s[p] == L')') {
                    p++;
                } else {
                    for (;;) {
                        args.push_back(Expr());
                        Ws();
                        if (p < s.size() && s[p] == L',') { p++; continue; }
                        if (p < s.size() && s[p] == L')') p++;
                        break;
                    }
                }
                if (LowerW(id) == L"getproperty") {
                    if (args.size() == 1) return ResolveIdent(ToStr(args[0]), sc);
                    if (args.size() == 2) return Prop(args[0], ToStr(args[1]));
                    return Val{};
                }
                return CallFn(id, args);
            }
            if (id == L"true") return MakeBool(true);
            if (id == L"false") return MakeBool(false);
            if (id == L"null") return Val{};
            return ResolveIdent(id, sc);
        }
        p++;   // unknown character: skip it so parsing always makes progress
        return Val{};
    }
};

static Val EvalExpr(const std::wstring& expr, Scope const& sc) {
    Parser ps(expr, sc);
    return ps.Expr();
}

static size_t FindClose(const std::wstring& s, size_t from) {
    int depth = 1;
    wchar_t q = 0;
    for (size_t i = from; i < s.size(); i++) {
        wchar_t c = s[i];
        if (q) {
            if (c == L'\\') i++;
            else if (c == q) q = 0;
            continue;
        }
        if (c == L'\'' || c == L'"') q = c;
        else if (c == L'{') depth++;
        else if (c == L'}') {
            if (--depth == 0) return i;
        }
    }
    return std::wstring::npos;
}

// "text ${expr} more" -> string; a string that is exactly one ${expr} keeps the value's type
static Val Interpolate(const std::wstring& s, Scope const& sc) {
    if (s.find(L"${") == std::wstring::npos) return MakeStr(s);
    std::wstring out;
    size_t i = 0;
    for (;;) {
        size_t a = s.find(L"${", i);
        if (a == std::wstring::npos) {
            out += s.substr(i);
            break;
        }
        out += s.substr(i, a - i);
        size_t e = FindClose(s, a + 2);
        if (e == std::wstring::npos) {
            out += s.substr(a);
            break;
        }
        Val v = EvalExpr(s.substr(a + 2, e - (a + 2)), sc);
        if (a == 0 && e + 1 == s.size()) return v;
        out += ToStr(v);
        i = e + 1;
    }
    return MakeStr(out);
}

static IJsonValue ExpandValue(IJsonValue const& v, Scope const& sc);
static IJsonValue ExpandObject(JsonObject const& o, Scope sc, bool applyData);

static void EmitOne(JsonObject const& o, Scope const& sc, JsonArray& out) {
    if (o.HasKey(L"$when")) {
        IJsonValue w = ExpandValue(o.GetNamedValue(L"$when"), sc);
        if (!Truthy(FromJson(w))) return;
    }
    IJsonValue e = ExpandObject(o, sc, false);
    out.Append(e);
}

static void ExpandArrayItem(IJsonValue const& e, Scope const& sc, JsonArray& out) {
    if (e.ValueType() != JsonValueType::Object) {
        IJsonValue x = ExpandValue(e, sc);
        if (x.ValueType() != JsonValueType::Null) out.Append(x);
        return;
    }
    JsonObject o = e.GetObject();
    if (!o.HasKey(L"$data")) {
        EmitOne(o, sc, out);
        return;
    }
    IJsonValue dv = ExpandValue(o.GetNamedValue(L"$data"), sc);
    if (dv.ValueType() == JsonValueType::Array) {
        int i = 0;
        for (auto const& item : dv.GetArray()) {
            Scope s2 = sc;
            s2.data = item;
            s2.index = i++;
            EmitOne(o, s2, out);
        }
    } else if (dv.ValueType() != JsonValueType::Null) {
        Scope s2 = sc;
        s2.data = dv;
        s2.index = -1;
        EmitOne(o, s2, out);
    }
}

static IJsonValue ExpandObject(JsonObject const& o, Scope sc, bool applyData) {
    if (applyData && o.HasKey(L"$data")) {
        IJsonValue dv = ExpandValue(o.GetNamedValue(L"$data"), sc);
        if (dv.ValueType() == JsonValueType::Object) {
            sc.data = dv;
            sc.index = -1;
        }
    }
    JsonObject out;
    for (auto const& kv : o) {
        winrt::hstring k = kv.Key();
        if (k == L"$data" || k == L"$when") continue;
        IJsonValue nv = ExpandValue(kv.Value(), sc);
        if (nv.ValueType() == JsonValueType::Null) continue;   // unresolved binding: leave the property out
        if (k == L"backgroundImage" && nv.ValueType() == JsonValueType::Object &&
            nv.GetObject().GetNamedString(L"url", L"").empty()) continue;
        out.SetNamedValue(k, nv);
    }
    return out;
}

static IJsonValue ExpandValue(IJsonValue const& v, Scope const& sc) {
    switch (v.ValueType()) {
        case JsonValueType::String: return ToJson(Interpolate(std::wstring(v.GetString().c_str()), sc));
        case JsonValueType::Array: {
            JsonArray out;
            for (auto const& e : v.GetArray()) ExpandArrayItem(e, sc, out);
            return out;
        }
        case JsonValueType::Object: return ExpandObject(v.GetObject(), sc, true);
        default: return v;
    }
}

// ---- small JSON accessors used by the renderer ----
static std::wstring JStr(JsonObject const& o, const wchar_t* k, const wchar_t* def = L"") {
    if (!o.HasKey(k)) return def;
    IJsonValue v = o.GetNamedValue(k);
    switch (v.ValueType()) {
        case JsonValueType::String: return std::wstring(v.GetString().c_str());
        case JsonValueType::Number: return FormatNum(v.GetNumber());
        case JsonValueType::Boolean: return v.GetBoolean() ? L"true" : L"false";
        default: return def;
    }
}


// ---- shared state ----

struct PendingAction {
    std::wstring verb, data;
};
static HANDLE g_stopEvent = nullptr;
static HANDLE g_catalogThread = nullptr;
static bool g_debugLog = false;

// ---- talking to the widget service (worker thread, MTA) ----

static HRESULT AwaitAsync(ComUnknown* op, DWORD timeoutMs) {
    IAsyncInfoABI* info = nullptr;
    HRESULT hr = op->QueryInterface(kIidAsyncInfo, (void**)&info);
    if (FAILED(hr) || !info) return FAILED(hr) ? hr : E_NOINTERFACE;
    ULONGLONG end = GetTickCount64() + timeoutMs;
    for (;;) {
        INT32 st = 0;
        hr = info->get_Status(&st);
        if (FAILED(hr)) break;
        if (st != 0) {   // 0 = Started
            if (st == 1) {
                hr = S_OK;
            } else {
                HRESULT ec = E_FAIL;
                info->get_ErrorCode(&ec);
                hr = FAILED(ec) ? ec : E_FAIL;
            }
            break;
        }
        if (GetTickCount64() > end) {
            info->Cancel();
            hr = HRESULT_FROM_WIN32(ERROR_TIMEOUT);
            break;
        }
        Sleep(15);
    }
    info->Release();
    return hr;
}

static IWidgetHostABI* ConnectHost() {
    ComUnknown* unk = nullptr;
    HRESULT hr = CoCreateInstance(kClsidHostMgr, nullptr, CLSCTX_LOCAL_SERVER, kIidIUnknown, (void**)&unk);
    if (FAILED(hr) || !unk) {
        Wh_Log(L"CardHost: cannot reach the widget service (0x%08X)", (unsigned)hr);
        return nullptr;
    }
    IWidgetHostABI* host = nullptr;
    hr = unk->QueryInterface(kIidHost, (void**)&host);
    unk->Release();
    if (FAILED(hr) || !host) {
        Wh_Log(L"CardHost: widget host interface not available (0x%08X)", (unsigned)hr);
        return nullptr;
    }
    HostContextObj* ctx = new HostContextObj();
    WindowsCreateString(kHostId, (UINT32)wcslen(kHostId), &ctx->id);
    hr = host->put_HostContext(ctx);
    ctx->Release();   // the service keeps its own reference
    if (FAILED(hr)) {
        Wh_Log(L"CardHost: registering as a widget host failed (0x%08X)", (unsigned)hr);
        host->Release();
        return nullptr;
    }
    Wh_Log(L"CardHost: registered as a widget host");
    return host;
}

// reuse the widget this host already owns, otherwise create it
static IWidgetABI* EnsureWidget(IWidgetHostABI* host, const std::wstring& defId, INT32 size) {
    IWidgetABI* found = nullptr;
    UINT32 n = 0;
    IWidgetABI** ws = nullptr;
    if (SUCCEEDED(host->GetWidgets(&n, &ws)) && ws) {
        for (UINT32 i = 0; i < n; i++) {
            if (!ws[i]) continue;
            HSTRING def = nullptr;
            bool match = false;
            if (SUCCEEDED(ws[i]->get_DefinitionId(&def)) && def) {
                match = HStr(def) == defId;
                WindowsDeleteString(def);
            }
            if (match && !found) found = ws[i];
            else ws[i]->Release();
        }
        CoTaskMemFree(ws);
    }
    if (found) {
        Wh_Log(L"CardHost: reusing the existing widget");
        return found;
    }
    HSTRING d = MakeHs(defId.c_str());
    void* op = nullptr;
    HRESULT hr = host->CreateWidgetAsync(d, size, &op);
    WindowsDeleteString(d);
    if (FAILED(hr) || !op) {
        Wh_Log(L"CardHost: CreateWidgetAsync failed (0x%08X)", (unsigned)hr);
        return nullptr;
    }
    hr = AwaitAsync((ComUnknown*)op, 20000);
    IWidgetABI* w = nullptr;
    if (SUCCEEDED(hr)) hr = ((IAsyncOpABI*)op)->GetResults(&w);
    ((ComUnknown*)op)->Release();
    if (FAILED(hr) || !w) {
        Wh_Log(L"CardHost: creating the widget failed (0x%08X)", (unsigned)hr);
        return nullptr;
    }
    Wh_Log(L"CardHost: widget created");
    return w;
}

static bool FetchString(IWidgetABI* w, bool wantTemplate, std::wstring& out) {
    void* op = nullptr;
    HRESULT hr = wantTemplate ? w->GetCardTemplateAsync(&op) : w->GetCardDataAsync(&op);
    if (FAILED(hr) || !op) return false;
    hr = AwaitAsync((ComUnknown*)op, 8000);
    HSTRING hs = nullptr;
    if (SUCCEEDED(hr)) hr = ((IAsyncOpABI*)op)->GetResults(&hs);
    ((ComUnknown*)op)->Release();
    if (FAILED(hr)) return false;
    out = HStr(hs);
    if (hs) WindowsDeleteString(hs);
    return true;
}

static void NotifyAction(IWidgetABI* w, const std::wstring& verb, const std::wstring& data) {
    HSTRING v = MakeHs(verb.c_str());
    HSTRING d = MakeHs(data.c_str());
    void* op = nullptr;
    HRESULT hr = w->NotifyActionInvokedAsync(v, d, &op);
    WindowsDeleteString(v);
    WindowsDeleteString(d);
    if (SUCCEEDED(hr) && op) {
        AwaitAsync((ComUnknown*)op, 10000);
        ((ComUnknown*)op)->Release();
    } else {
        Wh_Log(L"CardHost: sending the action failed (0x%08X)", (unsigned)hr);
    }
}

static IRandomAccessStream CopyStream(IRandomAccessStreamWithContentType const& src, bool& svg) {
    uint32_t size = (uint32_t)src.Size();
    DataReader rd(src.GetInputStreamAt(0));
    rd.LoadAsync(size).get();
    std::vector<uint8_t> bytes(size);
    rd.ReadBytes(bytes);
    std::string prefix(bytes.begin(), bytes.begin() + std::min<size_t>(size, 1024));
    svg = src.ContentType() == L"image/svg+xml" || prefix.find("<svg") != std::string::npos;
    InMemoryRandomAccessStream mem;
    DataWriter w(mem);
    w.WriteBytes(bytes);
    w.StoreAsync().get();
    w.DetachStream();
    mem.Seek(0);
    return mem;
}

// the title, provider icon and "customizable" flag the Widgets Board shows around the card
static bool SystemUsesLightTheme();
static void LoadMeta(const std::wstring& defId, std::wstring& title, IRandomAccessStream& icon, bool& svg, bool& customizable, INT32& sizeMask) {
    ComUnknown* unk = nullptr;
    if (FAILED(CoCreateInstance(kClsidCatalog, nullptr, CLSCTX_LOCAL_SERVER, kIidIUnknown, (void**)&unk)) || !unk) return;
    IWidgetCatalogABI* cat = nullptr;
    if (SUCCEEDED(unk->QueryInterface(kClsidCatalog, (void**)&cat)) && cat) {
        HSTRING id = MakeHs(defId.c_str());
        IWidgetDefinitionABI* d = nullptr;
        if (SUCCEEDED(cat->GetWidgetDefinition(id, &d)) && d) {
            HSTRING t = nullptr;
            if (SUCCEEDED(d->get_DisplayTitle(&t)) && t) {
                title = HStr(t);
                WindowsDeleteString(t);
            }
            UINT32 cn = 0;
            IWidgetCapabilityABI** caps = nullptr;
            if (SUCCEEDED(d->GetWidgetCapabilities(&cn, &caps)) && caps) {
                for (UINT32 k = 0; k < cn; k++) {
                    INT32 sz = -1;
                    if (caps[k] && SUCCEEDED(caps[k]->get_Size(&sz)) && sz >= 0 && sz <= 2) sizeMask |= (1 << sz);
                    if (caps[k]) caps[k]->Release();
                }
                CoTaskMemFree(caps);
            }
            IWidgetDefinition2ABI* d2 = nullptr;
            if (SUCCEEDED(d->QueryInterface(kIidWidgetDefinition2, (void**)&d2)) && d2) {
                unsigned char c = 0;
                if (SUCCEEDED(d2->get_IsCustomizable(&c))) customizable = c != 0;
                d2->Release();
            }
            void* raw = nullptr;
            IWidgetThemeResourcesABI* resources = nullptr;
            if (SUCCEEDED(d->GetThemeResource(SystemUsesLightTheme() ? 1 : 0, &resources)) && resources) {
                resources->get_Icon(&raw);
                resources->Release();
            }
            if (!raw) {
                IWidgetProviderDefinitionABI* provider = nullptr;
                if (SUCCEEDED(d->get_ProviderDefinition(&provider)) && provider) {
                    provider->get_Icon(&raw);
                    provider->Release();
                }
            }
            if (raw) {
                try {
                    winrt::Windows::Foundation::IUnknown u{raw, winrt::take_ownership_from_abi};
                    icon = CopyStream(u.as<IRandomAccessStreamReference>().OpenReadAsync().get(), svg);
                } catch (winrt::hresult_error const&) {}
            }
            d->Release();
        }
        WindowsDeleteString(id);
        cat->Release();
    }
    unk->Release();
}

// the pencil button: asks the widget's provider to open its own settings window
static bool NotifyCustomization(IWidgetABI* w) {
    IWidget2ABI* w2 = nullptr;
    if (FAILED(w->QueryInterface(kIidWidget2, (void**)&w2)) || !w2) {
        Wh_Log(L"CardHost: this widget does not support customization");
        return false;
    }
    void* op = nullptr;
    HRESULT hr = w2->NotifyCustomizationRequestedAsync(&op);
    if (SUCCEEDED(hr) && op) {
        hr = AwaitAsync((ComUnknown*)op, 10000);
        ((ComUnknown*)op)->Release();
    } else {
        Wh_Log(L"CardHost: customization request failed (0x%08X)", (unsigned)hr);
    }
    w2->Release();
    return SUCCEEDED(hr) && op;
}

// tells the widget which size it is shown at, so its provider sends the matching layout
static void SetWidgetSize(IWidgetABI* w, INT32 size) {
    void* op = nullptr;
    HRESULT hr = w->SetSizeAsync(size, &op);
    if (SUCCEEDED(hr) && op) {
        AwaitAsync((ComUnknown*)op, 10000);
        ((ComUnknown*)op)->Release();
        Wh_Log(L"CardHost: widget size set to %d (0 small, 1 medium, 2 large)", (int)size);
    } else {
        Wh_Log(L"CardHost: setting the widget size failed (0x%08X)", (unsigned)hr);
    }
}

// the requested size, or the nearest size the widget supports
static int PickSize(int want, INT32 mask) {
    if (mask == 0 || (mask & (1 << want))) return want;
    for (int s = want - 1; s >= 0; s--) {
        if (mask & (1 << s)) return s;
    }
    for (int s = want + 1; s <= 2; s++) {
        if (mask & (1 << s)) return s;
    }
    return want;
}

// ---- drawing: Microsoft's native Adaptive Cards renderer (AdaptiveCards.Rendering.Uwp) ----
// The mod loads Microsoft's two DLLs, creates the renderer on the Start menu's UI thread, hands it the finished
// card (template already expanded) and puts the XAML control it returns into the tile. Button clicks come back
// through the renderer's Action event and are forwarded to the widget. Nothing in the card is drawn by this mod.

static const GUID kIidActionHandler = {0x1898AA11, 0xF3A4, 0x5963, {0xB2, 0x72, 0x47, 0x12, 0x3F, 0x69, 0x66, 0xBE}};
static const GUID kIidAgile = {0x94EA2B94, 0xE9CC, 0x49E0, {0xC0, 0xFF, 0xEE, 0x64, 0xCA, 0x8F, 0x5B, 0x90}};
static const GUID kIidCardRenderer = {0xB886401F, 0x4B55, 0x5857, {0xB8, 0xD1, 0x90, 0xAB, 0xC1, 0x8D, 0xE6, 0xEE}};
static const GUID kIidHostConfigStatics = {0x05D079FC, 0x3C89, 0x58EA, {0xB5, 0x41, 0xA2, 0xD7, 0xD4, 0x83, 0x18, 0xDA}};
static const GUID kIidActionEventArgs = {0xB4F7436D, 0x1D0A, 0x55AE, {0x80, 0xFF, 0x6C, 0x70, 0x62, 0x00, 0xAF, 0x2A}};
static const GUID kIidExecuteAction = {0x16FF2257, 0xD886, 0x58AD, {0xAD, 0xAE, 0xDE, 0xFC, 0xFE, 0x30, 0x02, 0x84}};
static const GUID kIidSubmitAction = {0x54F42ECB, 0xF10C, 0x5AA2, {0xBD, 0x78, 0x9D, 0x6A, 0xBA, 0x2D, 0x73, 0x6F}};
static const GUID kIidOpenUrlAction = {0xB47A990B, 0x7EA6, 0x54DB, {0x80, 0x96, 0x61, 0x13, 0x4E, 0x92, 0xF4, 0x12}};

#if defined(_M_ARM64) || defined(__aarch64__)
static const wchar_t* kArch = L"arm64";
#else
static const wchar_t* kArch = L"x64";
#endif

static std::wstring g_libFolder;   // set from the settings in Start()
static int g_sizeOverride = -1;            // -1 = follow the tile, otherwise from the settings

// ---- hand-written ABI (order = metadata order in the two .winmd files) ----
struct IActivationFactoryABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE ActivateInstance(ComInspectable** instance) = 0;
};
typedef HRESULT(WINAPI* PFN_GetFactory)(HSTRING, IActivationFactoryABI**);

struct IAdaptiveCardRendererABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_ResourceResolvers(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HostConfig(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_HostConfig(void* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_OverrideStyles(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_OverrideStyles(void* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_FeatureRegistration(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_FeatureRegistration(void* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_OverflowMaxActions(unsigned char* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_OverflowMaxActions(unsigned char v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_OverflowButtonText(HSTRING* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_OverflowButtonText(HSTRING v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_OverflowButtonAccessibilityText(HSTRING* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_OverflowButtonAccessibilityText(HSTRING v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AddSelectActionMargin(unsigned char* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_AddSelectActionMargin(unsigned char v) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetFixedDimensions(UINT32 width, UINT32 height) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetFixedDimensions() = 0;
    virtual HRESULT STDMETHODCALLTYPE RenderAdaptiveCard(void* card, void** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE RenderAdaptiveCardFromJsonString(HSTRING json, void** result) = 0;
};
struct IAdaptiveHostConfigStaticsABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE FromJsonString(HSTRING json, void** result) = 0;
};
struct IAdaptiveHostConfigParseResultABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_HostConfig(void** v) = 0;
};
struct IVectorABI : ComInspectable {   // IVector<T>: GetAt, get_Size
    virtual HRESULT STDMETHODCALLTYPE GetAt(UINT32 index, void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(UINT32* v) = 0;
};
struct IRenderedAdaptiveCardABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_OriginatingCard(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_OriginatingHostConfig(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_FrameworkElement(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_UserInputs(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Errors(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Warnings(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_Action(void* handler, INT64* token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_Action(INT64 token) = 0;
};
struct IAdaptiveActionEventArgsABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Action(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Inputs(void** v) = 0;
};
struct IAdaptiveActionElementABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_ActionType(INT32* v) = 0;   // 2 Submit, 3 OpenUrl, 5 Execute
};
struct IAdaptiveExecuteActionABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_DataJson(void** v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_DataJson(void* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AssociatedInputs(INT32* v) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_AssociatedInputs(INT32 v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Verb(HSTRING* v) = 0;
};
struct IAdaptiveSubmitActionABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_DataJson(void** v) = 0;
};
struct IAdaptiveOpenUrlActionABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Url(void** v) = 0;
};
struct IAdaptiveInputsABI : ComInspectable {
    virtual HRESULT STDMETHODCALLTYPE AsJson(void** v) = 0;
};

// ---- tiles: every card tile in the grid has its own widget, worker thread and card ----

struct ActionHandler;
struct CardFrame;

struct Tile : std::enable_shared_from_this<Tile> {
    std::atomic<bool> redraw{true}, active{true};
    std::wstring key;                      // widget id, or a name such as "Phone Link" or "Witals|CPU"
    // worker side
    HANDLE thread = nullptr;
    HANDLE actionEvent = nullptr;
    std::mutex qLock;
    std::vector<PendingAction> queue;
    std::atomic<int> sizeWanted{0};        // 0 small, 1 medium, 2 large: follows the tile's height in cells
    // UI side (UI thread only)
    TextBlock title{nullptr}, status{nullptr};
    Image icon{nullptr};
    Button edit{nullptr};
    Border host{nullptr};
    DWORD owner = 0;
    bool wired = false;
    std::atomic<bool> editing{false};
    bool awaitingEditor = false;
    std::wstring normalCard, normalTemplate, dismissedTemplate, currentTemplate;
    PendingAction cancelAction;
    int applied = -1;
    std::wstring shownCard;
    std::shared_ptr<CardFrame> latest;     // newest frame that arrived before the tile was on screen
    IRenderedAdaptiveCardABI* rendered = nullptr;
    INT64 actionToken = 0;
    ActionHandler* handler = nullptr;
};

static std::mutex g_tilesLock;
static std::vector<std::shared_ptr<Tile>> g_tiles;

static void PostAction(Tile& t, const std::wstring& verb, const std::wstring& data) {
    {
        std::lock_guard<std::mutex> l(t.qLock);
        t.queue.push_back(PendingAction{verb, data});
    }
    if (t.actionEvent) SetEvent(t.actionEvent);
}

// ---- clicks coming back from the renderer (UI thread) ----

static std::wstring MergePayload(IJsonValue const& dv, JsonObject const& inputs) {
    bool hasInputs = inputs && inputs.Size() > 0;
    if (dv && dv.ValueType() == JsonValueType::Object) {
        JsonObject o = JsonObject::Parse(dv.GetObject().Stringify());   // copy, never edit the card
        if (hasInputs) {
            for (auto const& kv : inputs) o.SetNamedValue(kv.Key(), kv.Value());
        }
        return std::wstring(o.Stringify().c_str());
    }
    if (hasInputs) return std::wstring(inputs.Stringify().c_str());
    if (dv && dv.ValueType() != JsonValueType::Null) return std::wstring(dv.Stringify().c_str());   // e.g. a plain id
    return L"";
}

static IJsonValue JsonFromAbi(void* raw) {
    if (!raw) return nullptr;
    winrt::Windows::Foundation::IUnknown u{raw, winrt::take_ownership_from_abi};
    return u.as<IJsonValue>();
}

static void HandleAction(void* argsRaw, Tile* tile) {
    try {
        IAdaptiveActionEventArgsABI* ea = nullptr;
        if (FAILED(((ComUnknown*)argsRaw)->QueryInterface(kIidActionEventArgs, (void**)&ea)) || !ea) return;
        void* actRaw = nullptr;
        void* inRaw = nullptr;
        ea->get_Action(&actRaw);
        ea->get_Inputs(&inRaw);

        JsonObject inputs{nullptr};
        if (inRaw) {
            IAdaptiveInputsABI* ai = (IAdaptiveInputsABI*)inRaw;
            void* jraw = nullptr;
            if (SUCCEEDED(ai->AsJson(&jraw)) && jraw) {
                winrt::Windows::Foundation::IUnknown u{jraw, winrt::take_ownership_from_abi};
                inputs = u.as<JsonObject>();
            }
            ai->Release();
        }

        if (actRaw) {
            IAdaptiveActionElementABI* act = (IAdaptiveActionElementABI*)actRaw;
            INT32 type = 0;
            act->get_ActionType(&type);
            if (type == 5) {   // Action.Execute
                IAdaptiveExecuteActionABI* ex = nullptr;
                if (SUCCEEDED(act->QueryInterface(kIidExecuteAction, (void**)&ex)) && ex) {
                    void* draw = nullptr;
                    ex->get_DataJson(&draw);
                    HSTRING verb = nullptr;
                    ex->get_Verb(&verb);
                    PostAction(*tile, HStr(verb), MergePayload(JsonFromAbi(draw), inputs));
                    if (verb) WindowsDeleteString(verb);
                    ex->Release();
                }
            } else if (type == 2) {   // Action.Submit
                IAdaptiveSubmitActionABI* sb = nullptr;
                if (SUCCEEDED(act->QueryInterface(kIidSubmitAction, (void**)&sb)) && sb) {
                    void* draw = nullptr;
                    sb->get_DataJson(&draw);
                    PostAction(*tile, L"", MergePayload(JsonFromAbi(draw), inputs));
                    sb->Release();
                }
            } else if (type == 3) {   // Action.OpenUrl
                IAdaptiveOpenUrlActionABI* ou = nullptr;
                if (SUCCEEDED(act->QueryInterface(kIidOpenUrlAction, (void**)&ou)) && ou) {
                    void* uraw = nullptr;
                    if (SUCCEEDED(ou->get_Url(&uraw)) && uraw) {
                        winrt::Windows::Foundation::IUnknown u{uraw, winrt::take_ownership_from_abi};
                        auto uri = u.as<winrt::Windows::Foundation::Uri>();
                        ShellExecuteW(nullptr, L"open", uri.AbsoluteUri().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                    }
                    ou->Release();
                }
            }
            act->Release();
        }
        ea->Release();
    } catch (...) {
    }
}

struct IActionHandlerABI : ComUnknown {   // TypedEventHandler<RenderedAdaptiveCard, AdaptiveActionEventArgs>
    virtual HRESULT STDMETHODCALLTYPE Invoke(void* sender, void* args) = 0;
};
struct ActionHandler final : IActionHandlerABI {
    volatile LONG ref = 1;
    Tile* tile;
    explicit ActionHandler(Tile* t) : tile(t) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) {
        if (!ppv) return E_POINTER;
        if (IsEqualGUID(riid, kIidIUnknown) || IsEqualGUID(riid, kIidActionHandler) || IsEqualGUID(riid, kIidAgile)) {
            *ppv = static_cast<IActionHandlerABI*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return (ULONG)InterlockedIncrement(&ref); }
    ULONG STDMETHODCALLTYPE Release() {
        ULONG r = (ULONG)InterlockedDecrement(&ref);
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE Invoke(void*, void* args) {
        HandleAction(args, tile);
        return S_OK;
    }
};

// ---- loading and creating the renderer (UI thread only) ----

static HMODULE g_hObjectModel = nullptr, g_hRendering = nullptr;
static IAdaptiveCardRendererABI* g_renderer = nullptr;
static std::wstring g_rendererError;   // non-empty = setup failed; shown in the tile

static std::wstring HexW(HRESULT hr) {
    wchar_t b[16];
    swprintf_s(b, L"0x%08X", (unsigned)hr);
    return b;
}

static bool SystemUsesLightTheme() {
    DWORD v = 0, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS) {
        return v != 0;
    }
    return false;
}
static const wchar_t* HostThemeName() { return SystemUsesLightTheme() ? L"light" : L"dark"; }

// colors are #AARRGGBB (Adaptive Cards convention); light/dark follows the system setting
static std::wstring HostConfigJson(bool light) {
    std::wstring fg = light ? L"#FF1B1B1B" : L"#FFFFFFFF";
    std::wstring sub = light ? L"#99000000" : L"#C8FFFFFF";
    std::wstring emph = light ? L"#14000000" : L"#1AFFFFFF";
    using namespace winrt::Windows::UI::ViewManagement;
    auto accentColor = UISettings().GetColorValue(light ? UIColorType::AccentDark1 : UIColorType::AccentLight1);
    wchar_t accent[10];
    swprintf_s(accent, L"#FF%02X%02X%02X", accentColor.R, accentColor.G, accentColor.B);
    auto set = [&](const wchar_t* style, const std::wstring& bg) {
        return std::wstring(L"\"") + style + L"\":{\"backgroundColor\":\"" + bg + L"\",\"foregroundColors\":{"
               L"\"default\":{\"default\":\"" + fg + L"\",\"subtle\":\"" + sub + L"\"},"
               L"\"dark\":{\"default\":\"#FF000000\",\"subtle\":\"#99000000\"},"
               L"\"light\":{\"default\":\"#FFFFFFFF\",\"subtle\":\"#CCFFFFFF\"},"
               L"\"accent\":{\"default\":\"" + std::wstring(accent) + L"\",\"subtle\":\"" + accent + L"\"},"
               L"\"good\":{\"default\":\"#FF6CCB5F\",\"subtle\":\"#FF6CCB5F\"},"
               L"\"warning\":{\"default\":\"#FFFCE100\",\"subtle\":\"#FFFCE100\"},"
               L"\"attention\":{\"default\":\"#FFFF99A4\",\"subtle\":\"#FFFF99A4\"}}}";
    };
    std::wstring j = L"{\"supportsInteractivity\":true,\"fontFamily\":\"Segoe UI Variable, Segoe UI\","
                     L"\"fontSizes\":{\"small\":12,\"default\":14,\"medium\":17,\"large\":21,\"extraLarge\":26},"
                     L"\"spacing\":{\"small\":4,\"default\":8,\"medium\":16,\"large\":24,\"extraLarge\":32,\"padding\":12},"
                     L"\"separator\":{\"lineThickness\":1,\"lineColor\":\"" + std::wstring(light ? L"#33000000" : L"#33FFFFFF") + L"\"},"
                     L"\"imageSizes\":{\"small\":32,\"medium\":52,\"large\":100},"
                     L"\"actions\":{\"maxActions\":5,\"spacing\":\"default\",\"buttonSpacing\":8,\"actionsOrientation\":\"horizontal\","
                     L"\"actionAlignment\":\"left\",\"showCard\":{\"actionMode\":\"inline\",\"inlineTopMargin\":8}},"
                     L"\"containerStyles\":{" + set(L"default", L"#00000000") + L"," + set(L"emphasis", emph) + L"," +
                     set(L"good", L"#336CCB5F") + L"," + set(L"attention", L"#33FF99A4") + L"," +
                     set(L"warning", L"#33FCE100") + L"," + set(L"accent", L"#334CC2FF") + L"}}";
    return j;
}

// "<folder>\<package>\runtimes\win10-<arch>\native\<dll>" (NuGet layout) or "<folder>\<dll>"
static std::wstring FindLib(const wchar_t* package, const wchar_t* dll) {
    std::wstring a = g_libFolder + L"\\" + package + L"\\runtimes\\win10-" + kArch + L"\\native\\" + dll;
    if (GetFileAttributesW(a.c_str()) != INVALID_FILE_ATTRIBUTES) return a;
    std::wstring b = g_libFolder + L"\\" + dll;
    if (GetFileAttributesW(b.c_str()) != INVALID_FILE_ATTRIBUTES) return b;
    return L"";
}

static bool EnsureRenderer() {
    if (g_renderer) return true;
    if (!g_rendererError.empty()) return false;   // already failed once: do not retry on every update

    auto fail = [](const std::wstring& msg) {
        g_rendererError = msg;
        Wh_Log(L"CardHost: %s", msg.c_str());
        return false;
    };

    std::wstring om = FindLib(L"AdaptiveCards.ObjectModel.Uwp", L"AdaptiveCards.ObjectModel.Uwp.dll");
    std::wstring rd = FindLib(L"AdaptiveCards.Rendering.Uwp", L"AdaptiveCards.Rendering.Uwp.dll");
    if (om.empty() || rd.empty()) return fail(L"Adaptive Cards DLLs not found in " + g_libFolder);
    g_hObjectModel = LoadLibraryExW(om.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!g_hObjectModel) return fail(L"cannot load the ObjectModel dll (error " + std::to_wstring(GetLastError()) + L")");
    g_hRendering = LoadLibraryExW(rd.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!g_hRendering) return fail(L"cannot load the Rendering dll (error " + std::to_wstring(GetLastError()) + L")");

    auto getFactory = (PFN_GetFactory)GetProcAddress(g_hRendering, "DllGetActivationFactory");
    if (!getFactory) return fail(L"the Rendering dll has no activation entry point");

    HSTRING cls = MakeHs(L"AdaptiveCards.Rendering.Uwp.AdaptiveCardRenderer");
    IActivationFactoryABI* af = nullptr;
    HRESULT hr = getFactory(cls, &af);
    WindowsDeleteString(cls);
    if (FAILED(hr) || !af) return fail(L"no factory for the card renderer (" + HexW(hr) + L")");
    ComInspectable* inst = nullptr;
    hr = af->ActivateInstance(&inst);
    af->Release();
    if (FAILED(hr) || !inst) {
        return fail(L"cannot create the card renderer (" + HexW(hr) +
                    L"); 0x8001010E would mean it was created off the UI thread");
    }
    hr = inst->QueryInterface(kIidCardRenderer, (void**)&g_renderer);
    inst->Release();
    if (FAILED(hr) || !g_renderer) return fail(L"the card renderer does not expose the expected interface");

    // dark / light colors
    HSTRING hcls = MakeHs(L"AdaptiveCards.Rendering.Uwp.AdaptiveHostConfig");
    IActivationFactoryABI* haf = nullptr;
    hr = getFactory(hcls, &haf);
    WindowsDeleteString(hcls);
    if (SUCCEEDED(hr) && haf) {
        IAdaptiveHostConfigStaticsABI* st = nullptr;
        if (SUCCEEDED(haf->QueryInterface(kIidHostConfigStatics, (void**)&st)) && st) {
            std::wstring cfg = HostConfigJson(SystemUsesLightTheme());
            HSTRING hs = MakeHs(cfg.c_str());
            void* resRaw = nullptr;
            if (SUCCEEDED(st->FromJsonString(hs, &resRaw)) && resRaw) {
                IAdaptiveHostConfigParseResultABI* res = (IAdaptiveHostConfigParseResultABI*)resRaw;
                void* hcRaw = nullptr;
                if (SUCCEEDED(res->get_HostConfig(&hcRaw)) && hcRaw) {
                    g_renderer->put_HostConfig(hcRaw);
                    ((ComUnknown*)hcRaw)->Release();
                }
                res->Release();
            }
            WindowsDeleteString(hs);
            st->Release();
        }
        haf->Release();
    }
    Wh_Log(L"CardHost: card renderer ready (%s)", g_libFolder.c_str());
    return true;
}

static void LogCardIssues(IRenderedAdaptiveCardABI* rc) {
    void* eraw = nullptr;
    if (SUCCEEDED(rc->get_Errors(&eraw)) && eraw) {
        IVectorABI* v = (IVectorABI*)eraw;
        UINT32 n = 0;
        v->get_Size(&n);
        if (n > 0) Wh_Log(L"CardHost: the renderer reported %u card error(s)", (unsigned)n);
        v->Release();
    }
    void* wraw = nullptr;
    if (SUCCEEDED(rc->get_Warnings(&wraw)) && wraw) {
        IVectorABI* v = (IVectorABI*)wraw;
        UINT32 n = 0;
        v->get_Size(&n);
        if (n > 0) Wh_Log(L"CardHost: the renderer reported %u card warning(s)", (unsigned)n);
        v->Release();
    }
}

static void RoundCardElements(DependencyObject const& node) {
    auto round = [](auto const& element) {
        auto background = element.Background();
        auto solid = background.template try_as<SolidColorBrush>();
        auto radius = element.CornerRadius();
        if (background && (!solid || solid.Color().A) &&
            !radius.TopLeft && !radius.TopRight && !radius.BottomLeft && !radius.BottomRight)
            element.CornerRadius({4,4,4,4});
    };
    if (auto border = node.try_as<Border>()) round(border);
    else if (auto grid = node.try_as<Grid>()) round(grid);
    else if (auto stack = node.try_as<StackPanel>()) round(stack);
    else if (auto control = node.try_as<Control>()) round(control);
    else if (auto rectangle = node.try_as<winrt::Windows::UI::Xaml::Shapes::Rectangle>()) {
        if (!rectangle.RadiusX() && !rectangle.RadiusY()) {
            rectangle.RadiusX(4); rectangle.RadiusY(4);
        }
    } else if (auto element = node.try_as<FrameworkElement>()) {
        auto panel = element.try_as<Panel>();
        if (element.try_as<Image>() || (panel && panel.Background())) {
            auto visual = Hosting::ElementCompositionPreview::GetElementVisual(element);
            if (!visual.Clip()) {
                auto geometry = visual.Compositor().CreateRoundedRectangleGeometry();
                geometry.CornerRadius({4,4});
                geometry.Size({static_cast<float>(element.ActualWidth()), static_cast<float>(element.ActualHeight())});
                element.SizeChanged([geometry](auto&&, SizeChangedEventArgs const& args) {
                    auto size = args.NewSize();
                    geometry.Size({size.Width, size.Height});
                });
                visual.Clip(visual.Compositor().CreateGeometricClip(geometry));
            }
        }
    }
    for (int i = 0, count = VisualTreeHelper::GetChildrenCount(node); i < count; ++i)
        RoundCardElements(VisualTreeHelper::GetChild(node, i));
}

// replaces the tile's card with a freshly rendered one
static bool RenderInto(Tile& t, const std::wstring& json) {
    if (json == t.shownCard) return true;   // nothing changed

    UINT32 w = (UINT32)t.host.ActualWidth(), h = (UINT32)t.host.ActualHeight();
    if (t.editing) g_renderer->ResetFixedDimensions();
    else if (w > 0 && h > 0) g_renderer->SetFixedDimensions(w, h);   // lets "height: stretch" know how much room there is

    HSTRING hs = MakeHs(json.c_str());
    void* rraw = nullptr;
    HRESULT hr = g_renderer->RenderAdaptiveCardFromJsonString(hs, &rraw);
    WindowsDeleteString(hs);
    if (FAILED(hr) || !rraw) {
        Wh_Log(L"CardHost: rendering the card failed (0x%08X)", (unsigned)hr);
        return false;
    }
    IRenderedAdaptiveCardABI* rc = (IRenderedAdaptiveCardABI*)rraw;
    LogCardIssues(rc);

    void* feRaw = nullptr;
    if (FAILED(rc->get_FrameworkElement(&feRaw)) || !feRaw) {
        Wh_Log(L"CardHost: the renderer returned no control");
        rc->Release();
        return false;
    }
    winrt::Windows::Foundation::IUnknown u{feRaw, winrt::take_ownership_from_abi};
    FrameworkElement fe = u.as<FrameworkElement>();
    fe.Loaded([](auto const& sender, auto&&) { RoundCardElements(sender.template as<DependencyObject>()); });
    if (t.editing) {
        ScrollViewer scroll;
        // The Adaptive Cards panel hides overflowing controls during layout.
        // Give the editor a board-sized canvas inside the tile-sized viewport.
        fe.MinHeight(std::max(464.0, static_cast<double>(h)));
        scroll.VerticalScrollBarVisibility(ScrollBarVisibility::Visible);
        scroll.HorizontalScrollMode(ScrollMode::Disabled);
        scroll.VerticalScrollMode(ScrollMode::Enabled);
        scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
        scroll.Content(fe);
        t.host.Child(scroll);
    } else {
        t.host.Child(fe);
    }

    INT64 token = 0;
    rc->add_Action(static_cast<IActionHandlerABI*>(t.handler), &token);
    if (t.rendered) {   // release the previous card
        t.rendered->remove_Action(t.actionToken);
        t.rendered->Release();
    }
    t.rendered = rc;
    t.actionToken = token;
    t.shownCard = json;
    return true;
}

// ---- the widget catalog: everything the Windows widget service offers on this PC ----

struct WidgetInfo {
    std::wstring id, title, provider;
    INT32 sizeMask = 0;          // bit 0 small, bit 1 medium, bit 2 large
    bool customizable = false;
    INT32 type = 0;              // 0 native card, 1 web based
};
static std::mutex g_catLock;
static std::vector<WidgetInfo> g_catalog;
static std::atomic<bool> g_catalogReady{false};

// copy of the catalog (for a future "add a widget" picker)
static std::vector<WidgetInfo> Catalog() {
    std::lock_guard<std::mutex> l(g_catLock);
    return g_catalog;
}

static std::wstring SizesText(INT32 mask) {
    std::wstring s;
    if (mask & 1) s += L"S";
    if (mask & 2) s += L"M";
    if (mask & 4) s += L"L";
    return s;
}

static void ReadDefinition(IWidgetDefinitionABI* d, WidgetInfo& w) {
    HSTRING h = nullptr;
    if (SUCCEEDED(d->get_Id(&h)) && h) {
        w.id = HStr(h);
        WindowsDeleteString(h);
    }
    h = nullptr;
    if (SUCCEEDED(d->get_DisplayTitle(&h)) && h) {
        w.title = HStr(h);
        WindowsDeleteString(h);
    }
    IWidgetProviderDefinitionABI* pd = nullptr;
    if (SUCCEEDED(d->get_ProviderDefinition(&pd)) && pd) {
        h = nullptr;
        if (SUCCEEDED(pd->get_DisplayName(&h)) && h) {
            w.provider = HStr(h);
            WindowsDeleteString(h);
        }
        pd->Release();
    }
    UINT32 cn = 0;
    IWidgetCapabilityABI** caps = nullptr;
    if (SUCCEEDED(d->GetWidgetCapabilities(&cn, &caps)) && caps) {
        for (UINT32 k = 0; k < cn; k++) {
            INT32 sz = -1;
            if (caps[k] && SUCCEEDED(caps[k]->get_Size(&sz)) && sz >= 0 && sz <= 2) w.sizeMask |= (1 << sz);
            if (caps[k]) caps[k]->Release();
        }
        CoTaskMemFree(caps);
    }
    IWidgetDefinition2ABI* d2 = nullptr;
    if (SUCCEEDED(d->QueryInterface(kIidWidgetDefinition2, (void**)&d2)) && d2) {
        unsigned char c = 0;
        if (SUCCEEDED(d2->get_IsCustomizable(&c))) w.customizable = c != 0;
        INT32 ty = 0;
        if (SUCCEEDED(d2->get_Type(&ty))) w.type = ty;
        d2->Release();
    }
}

static std::vector<WidgetInfo> ReadCatalog() {
    std::vector<WidgetInfo> list;
    ComUnknown* unk = nullptr;
    if (FAILED(CoCreateInstance(kClsidCatalog, nullptr, CLSCTX_LOCAL_SERVER, kIidIUnknown, (void**)&unk)) || !unk) return list;
    IWidgetCatalogABI* cat = nullptr;
    if (SUCCEEDED(unk->QueryInterface(kClsidCatalog, (void**)&cat)) && cat) {
        UINT32 n = 0;
        void** items = nullptr;
        if (SUCCEEDED(cat->GetWidgetDefinitions(&n, &items)) && items) {
            for (UINT32 i = 0; i < n; i++) {
                IWidgetDefinitionABI* d = (IWidgetDefinitionABI*)items[i];
                if (!d) continue;
                WidgetInfo w;
                ReadDefinition(d, w);
                if (!w.id.empty()) list.push_back(w);
                d->Release();
            }
            CoTaskMemFree(items);
        }
        cat->Release();
    }
    unk->Release();
    return list;
}

static std::wstring TrimKey(std::wstring s) {
    size_t b = 0, e = s.size();
    while (b < e && iswspace(s[b])) b++;
    while (e > b && iswspace(s[e - 1])) e--;
    return s.substr(b, e - b);
}

// a tile's key can be a widget id, a title ("Phone Link") or "Provider|Title" ("Witals|CPU")
static bool ResolveWidget(const std::wstring& keyIn, WidgetInfo& out) {
    std::wstring key = LowerW(TrimKey(keyIn));
    std::lock_guard<std::mutex> l(g_catLock);
    for (auto const& w : g_catalog) {
        if (LowerW(w.id) == key) { out = w; return true; }
    }
    size_t bar = key.find(L'|');
    if (bar != std::wstring::npos) {
        std::wstring p = TrimKey(key.substr(0, bar)), ti = TrimKey(key.substr(bar + 1));
        for (auto const& w : g_catalog) {
            if (LowerW(w.provider) == p && LowerW(w.title) == ti) { out = w; return true; }
        }
        return false;
    }
    for (auto const& w : g_catalog) {
        if (LowerW(w.title) == key) { out = w; return true; }
    }
    return false;
}

static void LogCatalog(std::vector<WidgetInfo> const& list) {
    Wh_Log(L"CardHost: the widget service offers %u widgets. Use any of these as a tile key:", (unsigned)list.size());
    for (auto const& w : list) {
        Wh_Log(L"CardHost:   \"%s|%s\"  sizes %s%s%s  id %s", w.provider.c_str(), w.title.c_str(), SizesText(w.sizeMask).c_str(),
               w.customizable ? L"  (has settings)" : L"", w.type == 1 ? L"  (web based, not supported)" : L"", w.id.c_str());
    }
}

static DWORD WINAPI CatalogWorker(LPVOID) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }
    ULONGLONG next = 0;
    size_t lastCount = (size_t)-1;
    while (WaitForSingleObject(g_stopEvent, 0) != WAIT_OBJECT_0) {
        ULONGLONG now = GetTickCount64();
        if (now >= next) {
            std::vector<WidgetInfo> list = ReadCatalog();
            if (!list.empty()) {
                {
                    std::lock_guard<std::mutex> l(g_catLock);
                    g_catalog = list;
                }
                g_catalogReady = true;
                if (list.size() != lastCount) LogCatalog(list);   // logged at start and whenever widgets are added or removed
                lastCount = list.size();
                next = now + 30000;
            } else {
                next = now + 5000;
            }
        }
        WaitForSingleObject(g_stopEvent, 1000);
    }
    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

// ---- hand-over to the UI thread ----

// Providers supply their own cancel action, which may be nested inside an ActionSet.
static bool FindCancelAction(IJsonValue const& value, PendingAction& result) {
    if (value.ValueType() == JsonValueType::Array) {
        for (auto child : value.GetArray()) if (FindCancelAction(child, result)) return true;
    } else if (value.ValueType() == JsonValueType::Object) {
        auto object = value.GetObject();
        if (JStr(object, L"type") == L"Action.Execute") {
            auto verb = JStr(object, L"verb");
            auto name = LowerW(verb);
            if (name.starts_with(L"cancel") || name == L"exitcustomization") {
                result = {verb, object.HasKey(L"data") ? std::wstring(object.GetNamedValue(L"data").Stringify()) : L"{}"};
                return true;
            }
        }
        for (auto key : {L"body", L"items", L"columns", L"actions", L"selectAction"}) {
            if (object.HasKey(key) && FindCancelAction(object.GetNamedValue(key), result)) return true;
        }
    }
    return false;
}

struct CardFrame {
    std::shared_ptr<Tile> tile;
    int version = 0;
    std::wstring title;
    IRandomAccessStream icon{nullptr};
    bool svg = false;
    bool customizable = false;
    bool hasCard = false;
    std::wstring sourceTemplate;
    PendingAction cancelAction;
    bool settingsPayload = false;
    bool emptyHeader = false;
    std::wstring headerIcon;
    std::wstring cardJson;   // the expanded card
    std::wstring status;
};

static void ApplyOnUiThread(std::shared_ptr<CardFrame> f) {
    try {
        Tile& t = *f->tile;
        if (!t.wired || t.owner != GetCurrentThreadId()) return;
        if (!t.host.IsLoaded()) {   // not on screen yet: remember it, it is drawn as soon as the tile loads
            t.latest = f;
            return;
        }
        if (f->version <= t.applied) return;
        t.applied = f->version;

        if (f->hasCard) {
            if (t.awaitingEditor && f->sourceTemplate != t.normalTemplate) {
                t.awaitingEditor = false;
                if (!t.editing) {
                    t.dismissedTemplate = f->sourceTemplate;
                    if (!f->cancelAction.verb.empty())
                        PostAction(t, f->cancelAction.verb, f->cancelAction.data);
                }
            }
            if (t.editing && !t.currentTemplate.empty() && t.currentTemplate != t.normalTemplate &&
                f->sourceTemplate == t.normalTemplate) t.editing = false;
            if (f->settingsPayload && f->sourceTemplate != t.dismissedTemplate) t.editing = true;
            t.currentTemplate = f->sourceTemplate;
            t.cancelAction = f->cancelAction;
            if (t.normalCard.empty() && !t.cancelAction.verb.empty() && t.dismissedTemplate.empty())
                t.editing = true;
        }
        t.title.Text(winrt::hstring(f->title));
        t.edit.Visibility(f->customizable ? Visibility::Visible : Visibility::Collapsed);
        t.icon.Visibility(Visibility::Collapsed);
        if (!f->headerIcon.empty()) {
            try {
                BitmapImage image(winrt::Windows::Foundation::Uri(f->headerIcon));
                t.icon.Source(image); t.icon.Visibility(Visibility::Visible);
            } catch (hresult_error const&) {}
        }
        if (!f->emptyHeader && f->icon && t.icon.Visibility()!=Visibility::Visible) {
            if (f->svg) {
                SvgImageSource source;
                source.RasterizePixelWidth(32);
                source.SetSourceAsync(f->icon.CloneStream());
                t.icon.Source(source);
            } else {
                BitmapImage source;
                source.SetSourceAsync(f->icon.CloneStream());
                t.icon.Source(source);
            }
            t.icon.Visibility(Visibility::Visible);
        }

        bool drawn = false;
        std::wstring status = f->status;
        if (f->hasCard) {
            if (!EnsureRenderer()) status = g_rendererError;
            else {
                if (!t.editing && f->sourceTemplate != t.dismissedTemplate) {
                    t.normalCard = f->cardJson;
                    t.normalTemplate = f->sourceTemplate;
                    t.dismissedTemplate.clear();
                }
                drawn = RenderInto(t, t.editing || t.normalCard.empty() ? f->cardJson : t.normalCard);
            }
            if (!drawn && status.empty()) status = L"The card could not be drawn";
        }
        if (drawn) {
            t.status.Visibility(Visibility::Collapsed);
        } else {
            t.host.Child(winrt::Windows::UI::Xaml::UIElement{nullptr});
            t.shownCard.clear();
            t.status.Text(winrt::hstring(status));
            t.status.Visibility(Visibility::Visible);
        }
    } catch (winrt::hresult_error const& e) {
        static int shown = 0;
        if (shown++ < 5) Wh_Log(L"CardHost: updating a tile failed: %s", e.message().c_str());
    } catch (...) {
    }
}

static void DispatchToViews(std::shared_ptr<CardFrame> f) {
    try {
        for (auto view : CoreApplication::Views()) {
            view.Dispatcher().RunAsync(CoreDispatcherPriority::Low, [f] { ApplyOnUiThread(f); });
        }
    } catch (...) {
    }
}

// compact view of the expanded card for the log (long strings such as images are shortened)
static void Summarize(IJsonValue const& v, std::wstring& out) {
    switch (v.ValueType()) {
        case JsonValueType::String: {
            std::wstring s = v.GetString().c_str();
            out += L'"';
            if (s.size() > 90) {
                out += s.substr(0, 40);
                out += L"...[" + std::to_wstring(s.size()) + L" chars]";
            } else {
                out += s;
            }
            out += L'"';
            break;
        }
        case JsonValueType::Array: {
            out += L'[';
            bool f = true;
            for (auto const& e : v.GetArray()) {
                if (!f) out += L',';
                f = false;
                Summarize(e, out);
            }
            out += L']';
            break;
        }
        case JsonValueType::Object: {
            out += L'{';
            bool f = true;
            for (auto const& kv : v.GetObject()) {
                if (!f) out += L',';
                f = false;
                out += L'"';
                out += kv.Key().c_str();
                out += L"\":";
                Summarize(kv.Value(), out);
            }
            out += L'}';
            break;
        }
        default: out += std::wstring(v.Stringify().c_str()); break;
    }
}

static std::shared_ptr<CardFrame> BuildFrame(std::shared_ptr<Tile> tile, int version, const std::wstring& title,
                                             IRandomAccessStream const& icon, bool svg, bool customizable, int size,
                                             const std::wstring& tmpl, const std::wstring& data, const std::wstring& status) {
    auto f = std::make_shared<CardFrame>();
    f->tile = tile;
    f->version = version;
    f->title = title;
    f->icon = icon;
    f->svg = svg;
    f->customizable = customizable;
    f->status = status;
    if (!tmpl.empty()) {
        try {
            JsonObject t;
            if (JsonObject::TryParse(winrt::hstring(tmpl), t)) {
                JsonObject d;
                if (data.empty() || !JsonObject::TryParse(winrt::hstring(data), d)) d = JsonObject();
                JsonObject host;   // what the Widgets Board tells every card about itself
                host.SetNamedValue(L"hostTheme", JsonValue::CreateStringValue(HostThemeName()));
                host.SetNamedValue(L"widgetSize", JsonValue::CreateStringValue(size == 0 ? L"small" : size == 1 ? L"medium" : L"large"));
                host.SetNamedValue(L"isHeaderSupported",JsonValue::CreateBooleanValue(true));
                host.SetNamedValue(L"isSettingsPayload", JsonValue::CreateBooleanValue(tile && tile->editing.load()));
                for(auto flag:{L"isHeader",L"isWebSupported"})
                    host.SetNamedValue(flag, JsonValue::CreateBooleanValue(false));
                Scope sc;
                sc.root = d;
                sc.data = d;
                sc.host = host;
                // Some providers restore an editor after Start closes. Evaluate its
                // root condition in both contexts, independently of the pencil state.
                if (t.HasKey(L"$when")) {
                    auto condition = t.GetNamedValue(L"$when");
                    host.SetNamedValue(L"isSettingsPayload", JsonValue::CreateBooleanValue(false));
                    bool normal = Truthy(FromJson(ExpandValue(condition, sc)));
                    host.SetNamedValue(L"isSettingsPayload", JsonValue::CreateBooleanValue(true));
                    f->settingsPayload = !normal && Truthy(FromJson(ExpandValue(condition, sc)));
                    host.SetNamedValue(L"isSettingsPayload", JsonValue::CreateBooleanValue(f->settingsPayload || (tile && tile->editing.load())));
                }
                IJsonValue card = ExpandValue(t, sc);

                if(card.ValueType()==JsonValueType::Object) {
                    auto object=card.GetObject();
                    if(t.HasKey(L"header")) {
                        host.SetNamedValue(L"isHeader",JsonValue::CreateBooleanValue(true));
                        Scope headerScope = sc;
                        if (t.HasKey(L"$data")) {
                            auto context = ExpandValue(t.GetNamedValue(L"$data"), sc);
                            if (context.ValueType() == JsonValueType::Object) headerScope.data = context;
                        }
                        auto header=ExpandValue(t.GetNamedValue(L"header"),headerScope);
                        if(header.ValueType()==JsonValueType::String) f->title=header.GetString();
                        else if(header.ValueType()==JsonValueType::Object) {
                            auto details=header.GetObject();
                            if(details.HasKey(L"text")) f->title=JStr(details,L"text");
                            f->headerIcon=JStr(details,L"iconUrl");
                        } else if(header.ValueType()==JsonValueType::Null) {
                            f->emptyHeader=true; f->title.clear();
                        }
                        if (object.HasKey(L"header")) object.Remove(L"header");
                    }
                    if(!f->emptyHeader && object.HasKey(L"body") &&
                       object.GetNamedValue(L"body").ValueType()==JsonValueType::Array) {
                        auto reserve=JsonObject::Parse(LR"({"type":"Container","minHeight":"22px","spacing":"none","items":[{"type":"TextBlock","text":"\u200b","size":"small"}]})");
                        auto body = object.GetNamedArray(L"body");
                        if (size == 0 && tile && LowerW(tile->key).find(L"weather") != std::wstring::npos) {
                            for (auto child : body) {
                                if (child.ValueType() != JsonValueType::Object) continue;
                                auto element = child.GetObject();
                                auto spacing = LowerW(JStr(element, L"spacing"));
                                if (spacing == L"large" || spacing == L"medium")
                                    element.SetNamedValue(L"spacing", JsonValue::CreateStringValue(L"small"));
                            }
                        }
                        body.InsertAt(0, reserve);
                    }
                }
                f->sourceTemplate = tmpl;
                FindCancelAction(card, f->cancelAction);
                f->cardJson = card.Stringify().c_str();
                f->hasCard = true;
                f->status.clear();
                static std::atomic<int> loggedSummaries{0};
                if (g_debugLog && loggedSummaries++ < 3) {
                    std::wstring sm;
                    Summarize(card, sm);
                    LogChunks(L"expanded card (long strings shortened)", sm.substr(0, 6000));
                }
            } else {
                Wh_Log(L"CardHost: a card template is not valid JSON");
            }
        } catch (winrt::hresult_error const& e) {
            Wh_Log(L"CardHost: card expansion failed: %s", e.message().c_str());
        } catch (...) {
            Wh_Log(L"CardHost: card expansion failed");
        }
    }
    return f;
}

// TypedEventHandler<Widget, WidgetUpdatedEventArgs> from the Widgets platform metadata.
struct IWidgetUpdatedHandler : ComUnknown {
    virtual HRESULT STDMETHODCALLTYPE Invoke(ComInspectable*, ComInspectable*) = 0;
};
} // namespace cardhost
__CRT_UUID_DECL(cardhost::IWidgetUpdatedHandler, 0x363ffa1c, 0x6a4b, 0x501d, 0xb7, 0x53, 0x56, 0xda, 0x19, 0x91, 0xf5, 0xff)
namespace cardhost {
struct WidgetUpdateWake final : winrt::implements<WidgetUpdateWake, IWidgetUpdatedHandler> {
    explicit WidgetUpdateWake(HANDLE event) : wake(event) {}
    HRESULT STDMETHODCALLTYPE Invoke(ComInspectable*, ComInspectable*) noexcept override {
        SetEvent(wake.get());
        return S_OK;
    }
    winrt::handle wake;
};

static DWORD WINAPI TileWorker(LPVOID param) {
    Tile* tile = (Tile*)param;
    std::shared_ptr<Tile> self = tile->shared_from_this();
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }
    {
        IWidgetHostABI* host = nullptr;
        IWidgetABI* widget = nullptr;
        std::wstring defId, title, lastTemplate, lastData, lastStatus;
        IRandomAccessStream icon{nullptr};
        bool svg = false;
        bool customizable = false;
        INT32 sizeMask = 0;
        int appliedSize = -1;
        std::wstring status = L"Looking for the widget...";
        int version = 0;
        INT64 updateToken = 0;
        bool subscribed = false;
        auto unsubscribe = [&] {
            if (subscribed) widget->remove_WidgetUpdated(updateToken);
            subscribed = false;
        };
        ULONGLONG nextConnect = 0;
        bool needFrame = true;
        bool loggedData = false;

        while (WaitForSingleObject(g_stopEvent, 0) != WAIT_OBJECT_0) {
            ULONGLONG now = GetTickCount64();

            if (!tile->active) {
                unsubscribe();
                std::vector<PendingAction> pending;
                {
                    std::lock_guard<std::mutex> lock(tile->qLock);
                    pending.swap(tile->queue);
                }
                for (const auto& action : pending)
                    if (widget && action.verb != kCustomizeVerb) NotifyAction(widget, action.verb, action.data);
                HANDLE waits[] = {g_stopEvent,tile->actionEvent};
                WaitForMultipleObjects(2,waits,FALSE,INFINITE);
                continue;
            }

            if (defId.empty()) {   // which widget is this tile? (an id, or a name from the catalog)
                WidgetInfo info;
                if (ResolveWidget(tile->key, info)) {
                    defId = info.id;
                    title = info.title;
                    sizeMask = info.sizeMask;
                    customizable = info.customizable;
                    status = L"Connecting to the widget service...";
                    Wh_Log(L"CardHost: tile \"%s\" shows %s", tile->key.c_str(), defId.c_str());
                } else {
                    status = g_catalogReady ? std::wstring(L"Widget not found: ") + tile->key : std::wstring(L"Looking for the widget...");
                }
            }

            if (!defId.empty() && !widget && now >= nextConnect) {
                host = ConnectHost();
                if (host) widget = EnsureWidget(host, defId, PickSize(tile->sizeWanted.load(), sizeMask));
                if (widget) {
                    sizeMask = 0;
                    appliedSize = -1;
                    LoadMeta(defId, title, icon, svg, customizable, sizeMask);
                    status = L"Waiting for the widget...";
                    lastTemplate.clear();
                    lastData.clear();
                    loggedData = false;
                } else {
                    if (host) {
                        host->Release();
                        host = nullptr;
                    }
                    nextConnect = now + 15000;
                    status = L"Widget service unavailable";
                }
            }

            if (widget) {
                if (!subscribed) {
                    HANDLE wake = nullptr;
                    if (DuplicateHandle(GetCurrentProcess(), tile->actionEvent, GetCurrentProcess(),
                                        &wake, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
                        auto handler = winrt::make_self<WidgetUpdateWake>(wake);
                        subscribed = SUCCEEDED(widget->add_WidgetUpdated(static_cast<IWidgetUpdatedHandler*>(handler.get()), &updateToken));
                    }
                }
                std::vector<PendingAction> acts;
                {
                    std::lock_guard<std::mutex> l(tile->qLock);
                    acts.swap(tile->queue);
                }
                for (auto const& a : acts) {
                    if (a.verb == kCustomizeVerb) {
                        if (!NotifyCustomization(widget)) tile->editing = false;
                        needFrame = true;
                    }
                    else NotifyAction(widget, a.verb, a.data);
                }

                int want = PickSize(tile->sizeWanted.load(), sizeMask);
                if (want != appliedSize) {   // the tile was (re)sized: tell the widget, so it sends that layout
                    SetWidgetSize(widget, want);
                    appliedSize = want;
                    needFrame = true;
                }

                std::wstring t, d;
                bool ok = FetchString(widget, true, t) && FetchString(widget, false, d);
                if (!ok) {
                    Wh_Log(L"CardHost: lost the widget service for \"%s\", reconnecting", tile->key.c_str());
                    unsubscribe();
                    widget->Release();
                    widget = nullptr;
                    if (host) {
                        host->Release();
                        host = nullptr;
                    }
                    nextConnect = now + 5000;
                    status = L"Lost the widget service";
                } else if (t != lastTemplate || d != lastData) {
                    if (g_debugLog && t != lastTemplate) LogChunks(L"card template", t);
                    if (g_debugLog && !loggedData && !d.empty()) {
                        LogChunks(L"card data", d);
                        loggedData = true;
                    }
                    lastTemplate = t;
                    lastData = d;
                    needFrame = true;
                }
            }

            if (status != lastStatus) {
                lastStatus = status;
                needFrame = true;
            }
            if (tile->redraw.exchange(false)) needFrame = true;
            if (needFrame) {
                DispatchToViews(BuildFrame(self, ++version, title, icon, svg, customizable, appliedSize >= 0 ? appliedSize : tile->sizeWanted.load(),
                                           widget ? lastTemplate : std::wstring(), lastData, status));
                needFrame = false;
            }

            HANDLE waits[2] = {g_stopEvent, tile->actionEvent};
            WaitForMultipleObjects(2, waits, FALSE, 1500);   // a click or a resize wakes this up immediately
        }
        unsubscribe();
        if (widget) widget->Release();
        if (host) host->Release();
    }
    try {
        winrt::uninit_apartment();
    } catch (...) {
    }
    return 0;
}

// called on the UI thread right after a card tile has been created
static void Wire(FrameworkElement const& r) {
    std::wstring key = std::wstring(winrt::unbox_value_or<winrt::hstring>(r.Tag(), L"").c_str());
    auto title = Get<TextBlock>(r, L"CardTitle");
    auto status = Get<TextBlock>(r, L"CardStatus");
    auto icon = Get<Image>(r, L"CardIcon");
    auto edit = Get<Button>(r, L"CardEdit");
    auto host = Get<Border>(r, L"CardHost");
    if (key.empty() || !title || !status || !icon || !edit || !host) {
        Wh_Log(L"CardHost: a card tile without a widget key was ignored");
        return;
    }

    std::shared_ptr<Tile> tile;
    {
        std::lock_guard<std::mutex> l(g_tilesLock);
        for (auto& t : g_tiles) {
            if (t->key == key) {
                tile = t;
                break;
            }
        }
    }
    bool isNew = !tile;
    if (isNew) {
        tile = std::make_shared<Tile>();
        tile->key = key;
        tile->actionEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        tile->handler = new ActionHandler(tile.get());
    } else if (tile->rendered) {   // the tile was rebuilt: let go of the old card
        tile->rendered->remove_Action(tile->actionToken);
        tile->rendered->Release();
        tile->rendered = nullptr;
    }
    tile->shownCard.clear();
    tile->latest = nullptr;
    tile->applied = -1;
    tile->title = title;
    tile->status = status;
    tile->icon = icon;
    tile->edit = edit;
    tile->host = host;
    tile->owner = GetCurrentThreadId();
    tile->wired = true;
    tile->active = true;

    auto refreshSize=[tile,root=make_weak(r)] {
        auto el=root.get();
        if(!el || !tile->wired) return;
        int size=(Grid::GetRowSpan(el)>=3 || Grid::GetColumnSpan(el)>=3) ? 2 : Grid::GetRowSpan(el)>=2 ? 1 : 0;
        tile->sizeWanted=g_sizeOverride>=0?g_sizeOverride:size;
        tile->shownCard.clear();
        tile->redraw=true;
        if(tile->actionEvent) SetEvent(tile->actionEvent);
    };
    refreshSize();
    host.SizeChanged([refreshSize](auto&&,auto&&){refreshSize();});

    edit.Click([tile](auto&&, auto&&) {
        std::lock_guard<std::mutex> lock(g_tilesLock);
        bool opening = !tile->editing;
        for (auto& other : g_tiles) {
            if (!other->wired || other->owner != GetCurrentThreadId() || !other->editing) continue;
            other->editing = false;
            other->dismissedTemplate = other->currentTemplate;
            if (!other->cancelAction.verb.empty())
                PostAction(*other, other->cancelAction.verb, other->cancelAction.data);
            other->shownCard.clear();
            if (!other->normalCard.empty()) RenderInto(*other, other->normalCard);
        }
        if (opening) {
            tile->editing = true;
            tile->awaitingEditor = true;
            tile->shownCard.clear();
            PostAction(*tile, kCustomizeVerb, L"");
        }
    });
    host.Unloaded([tile](auto const& sender, auto&&) {
        if (!tile->host || tile->host != sender.template as<Border>()) return;
        tile->active = false;
        SetEvent(tile->actionEvent);
    });
    host.Loaded([tile](auto const& sender, auto&&) {
        if (!tile->host || tile->host != sender.template as<Border>()) return;
        tile->active = true;
        SetEvent(tile->actionEvent);
        if (tile->latest) {
            std::shared_ptr<CardFrame> f = tile->latest;
            tile->latest = nullptr;
            tile->applied = -1;
            ApplyOnUiThread(f);
        }
    });

    if (isNew) {
        std::lock_guard<std::mutex> l(g_tilesLock);
        g_tiles.push_back(tile);
        tile->thread = CreateThread(nullptr, 0, TileWorker, tile.get(), 0, nullptr);
    }
}

static void Detach(const std::wstring& key) {
    std::lock_guard<std::mutex> lock(g_tilesLock);
    for (auto& tile : g_tiles) {
        if (tile->key != key || tile->owner != GetCurrentThreadId()) continue;
        if (tile->editing && !tile->cancelAction.verb.empty())
            PostAction(*tile, tile->cancelAction.verb, tile->cancelAction.data);
        tile->editing = false;
        tile->wired = false;
        tile->active = false;
        if (tile->rendered) {
            tile->rendered->remove_Action(tile->actionToken);
            tile->rendered->Release();
            tile->rendered = nullptr;
        }
        tile->latest.reset();
        tile->title=nullptr; tile->status=nullptr; tile->icon=nullptr;
        tile->edit=nullptr; tile->host=nullptr;
        if (tile->actionEvent) SetEvent(tile->actionEvent);
        break;
    }
}

// ---- the tile itself: the card fills it, the header (icon, name, settings pencil) sits on top ----

static std::wstring XmlAttr(const std::wstring& s) {
    std::wstring o;
    for (wchar_t c : s) {
        if (c == L'&') o += L"&amp;";
        else if (c == L'<') o += L"&lt;";
        else if (c == L'>') o += L"&gt;";
        else if (c == L'"') o += L"&quot;";
        else o += c;
    }
    return o;
}

// key = widget id, title or "Provider|Title" (see the list in the log)
static std::wstring TileXaml(const wchar_t* key) {
    return std::wstring(LR"X(<Border Tag=")X") + XmlAttr(key) +
           LR"X(" CornerRadius="8" Background="#20888888" BorderBrush="#10000000" BorderThickness="1"><Grid><Border Name="CardHost" /><TextBlock Name="CardStatus" Text="Loading..." FontSize="12" Opacity="0.6" TextWrapping="Wrap" TextAlignment="Center" HorizontalAlignment="Center" VerticalAlignment="Center" Margin="12" /><Grid VerticalAlignment="Top" Margin="12,12,12,0" MinHeight="24"><Grid.ColumnDefinitions><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions><StackPanel Orientation="Horizontal" Spacing="8" VerticalAlignment="Center"><Image Name="CardIcon" Width="16" Height="16" Visibility="Collapsed" VerticalAlignment="Center" /><TextBlock Name="CardTitle" Text="" FontSize="13" VerticalAlignment="Center" /></StackPanel><Button Name="CardEdit" Grid.Column="1" Visibility="Collapsed" Width="24" Height="24" MinWidth="0" MinHeight="0" Padding="0" CornerRadius="4" BorderThickness="0" Background="Transparent" FontFamily="Segoe Fluent Icons" FontSize="12" Content="&#xE70F;" /></Grid></Grid></Border>)X";
}

static constexpr wchar_t kPhoneLinkId[] =
    L"Microsoft.YourPhone_8wekyb3d8bbwe!App!!PhoneLinkApp!!PhoneLinkWidget";

// ---- settings (everything machine specific is a setting, with working defaults) ----

static std::wstring ReadSetting(const wchar_t* name, const wchar_t* def) {
    PCWSTR v = Wh_GetStringSetting(name);
    std::wstring s = v ? v : L"";
    if (v) Wh_FreeStringSetting(v);
    return s.empty() ? std::wstring(def) : s;
}

static void LoadSettings() {
    std::wstring mode = LowerW(ReadSetting(L"cardSizeMode", L"auto"));   // auto = follow each tile's size
    g_sizeOverride = mode == L"large" ? 2 : mode == L"medium" ? 1 : mode == L"small" ? 0 : -1;
    g_debugLog = LowerW(ReadSetting(L"cardDebugLog", L"off")) == L"on";
    std::wstring folder = ReadSetting(L"cardLibraryFolder", L"%ProgramData%\\AdaptiveCards");
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD n = ExpandEnvironmentStringsW(folder.c_str(), buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    g_libFolder = (n > 0 && n < sizeof(buf) / sizeof(buf[0])) ? std::wstring(buf) : folder;
    while (!g_libFolder.empty() && (g_libFolder.back() == L'\\' || g_libFolder.back() == L'/')) g_libFolder.pop_back();
}

static bool Start() {
    LoadSettings();
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_catalogThread = CreateThread(nullptr, 0, CatalogWorker, nullptr, 0, nullptr);
    return g_stopEvent && g_catalogThread;
}

static void Stop() {
    if (g_stopEvent) SetEvent(g_stopEvent);
    std::vector<std::shared_ptr<Tile>> tiles;
    {
        std::lock_guard<std::mutex> l(g_tilesLock);
        tiles = g_tiles;
    }
    for (auto& t : tiles) {
        if (t->actionEvent) SetEvent(t->actionEvent);
        if (t->thread) {
            WaitForSingleObject(t->thread, 5000);
            CloseHandle(t->thread);
            t->thread = nullptr;
        }
    }
    if (g_catalogThread) {
        WaitForSingleObject(g_catalogThread, 5000);
        CloseHandle(g_catalogThread);
        g_catalogThread = nullptr;
    }
    for (auto& t : tiles) {
        if (t->actionEvent) {
            CloseHandle(t->actionEvent);
            t->actionEvent = nullptr;
        }
    }
    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }
}

}  // namespace cardhost

namespace lyrics {
using namespace winrt::Windows::Data::Json;
using namespace winrt::Windows::UI::Xaml::Media;
using namespace winrt::Windows::UI::Xaml::Media::Imaging;

struct Word { std::wstring text; double start, end; };
struct Line { std::wstring text; double start, end; std::vector<Word> words; double vocalEnd = -1; bool marker = false, note = false; };
struct Song { std::wstring uri, art; std::vector<Line> lines; bool synced; double duration; bool karaoke = false; };
struct Face {
    Windows::UI::Text::FontWeight weight{700};
    Windows::UI::Text::FontStyle style = Windows::UI::Text::FontStyle::Normal;
    Windows::UI::Text::FontStretch stretch = Windows::UI::Text::FontStretch::Normal;
};
struct Settings {
    int port, forwardPort, previous, next, size, inactiveOpacity;
    bool karaoke;
    std::wstring family;
    Face face;
};
static Face ReadFace(IDWriteFont* font) {
    return {{static_cast<uint16_t>(font->GetWeight())},
            static_cast<Windows::UI::Text::FontStyle>(font->GetStyle()),
            static_cast<Windows::UI::Text::FontStretch>(font->GetStretch())};
}

static Face FontStyleOptions(std::wstring const& familyName, std::wstring const& selected) {
    constexpr auto path = L"lyrics.style";
    Wh_ClearDynamicSelectOptions(path);
    com_ptr<IDWriteFactory> factory;
    com_ptr<IDWriteFontCollection> collection;
    UINT32 index;
    BOOL found;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(factory.put()))) ||
        FAILED(factory->GetSystemFontCollection(collection.put())) ||
        FAILED(collection->FindFamilyName(familyName.c_str(),&index,&found)) || !found) return {};
    com_ptr<IDWriteFontFamily> family;
    if (FAILED(collection->GetFontFamily(index,family.put()))) return {};
    Face result;
    com_ptr<IDWriteFont> closest;
    if (SUCCEEDED(family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STRETCH_NORMAL,
                                               DWRITE_FONT_STYLE_NORMAL,closest.put())))
        result = ReadFace(closest.get());
    for (UINT32 i=0;i<family->GetFontCount();++i) {
        com_ptr<IDWriteFont> font;
        com_ptr<IDWriteLocalizedStrings> names;
        if (FAILED(family->GetFont(i,font.put())) || font->GetSimulations()!=DWRITE_FONT_SIMULATIONS_NONE ||
            FAILED(font->GetFaceNames(names.put())) || !names->GetCount()) continue;
        UINT32 locale=0, length;
        if (FAILED(names->FindLocaleName(L"en-us",&locale,&found)) || !found) locale=0;
        if (FAILED(names->GetStringLength(locale,&length))) continue;
        std::wstring name(length+1,L'\0');
        if (FAILED(names->GetString(locale,name.data(),length+1))) continue;
        name.resize(length);
        Wh_SetDynamicSelectOption(path,name.c_str(),name.c_str());
        if (!_wcsicmp(name.c_str(),selected.c_str())) result=ReadFace(font.get());
    }
    return result;
}
static std::mutex lock;
static Settings settings{};
static std::shared_ptr<const Song> song;
static std::wstring progressUri;
static double position, correction;
static ULONGLONG anchor;
static bool playing;
static std::atomic<bool> stopping{}, listening{};
static std::thread receiver, forwarder;
static std::condition_variable pending;
static std::shared_ptr<const std::string> latestLyrics, latestProgress;
static std::wstring lyricsUri;
static bool relayDirty = false;

static bool Forward(HINTERNET session, int port, PCWSTR path, const std::string& body) {
    using sysstats::WinHttpHandle;
    WinHttpHandle connection(WinHttpConnect(session,L"127.0.0.1",static_cast<INTERNET_PORT>(port),0));
    if (!connection.h) return false;
    WinHttpHandle request(WinHttpOpenRequest(connection.h,L"POST",path,nullptr,nullptr,nullptr,0));
    if (!request.h) return false;
    DWORD disabled = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
    DWORD length = static_cast<DWORD>(body.size());
    if (!WinHttpSetOption(request.h,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof(disabled)) ||
        !WinHttpSendRequest(request.h,L"Content-Type: application/json\r\nX-Lyrics-Relay: 1\r\n",-1L,
                            const_cast<char*>(body.data()),length,length,0) ||
        !WinHttpReceiveResponse(request.h,nullptr)) return false;
    DWORD status = 0, bytes = sizeof(status);
    return WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                               nullptr,&status,&bytes,nullptr) && status>=200 && status<300;
}

// Keep one snapshot per endpoint. A slow or absent overlay cannot stall Spotify.
static void RelayLoop() {
    sysstats::WinHttpHandle session(WinHttpOpen(L"StartMenuLyrics",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0));
    if (!session.h) return;
    WinHttpSetTimeouts(session.h,300,300,500,500);
    std::shared_ptr<const std::string> delivered;
    int destination = 0;
    std::unique_lock guard(lock);
    while (!stopping) {
        pending.wait(guard,[]{return stopping || relayDirty;});
        if (stopping) break;
        relayDirty = false;
        if (destination != settings.forwardPort) {
            destination = settings.forwardPort;
            delivered.reset();
        }
        if (!destination) continue;
        auto lyrics = latestLyrics;
        auto progress = latestProgress;
        guard.unlock();
        bool ok = true;
        if (lyrics && lyrics != delivered) {
            ok = Forward(session.h,destination,L"/lyrics",*lyrics);
            if (ok) delivered = lyrics;
        }
        if (ok && progress && !stopping) ok = Forward(session.h,destination,L"/progress",*progress);
        guard.lock();
        if (!ok) {
            delivered.reset();
            pending.wait_for(guard,std::chrono::seconds(1),[&]{return stopping || settings.forwardPort!=destination;});
        }
    }
}
static std::mutex lifecycle;

static void LoadSettings() {
    Settings value;
    value.port = Wh_GetIntSetting(L"lyrics.port");
    if (value.port < 1024 || value.port > 65535) value.port = 15000;
    value.forwardPort = Wh_GetIntSetting(L"lyrics.forwardPort");
    if (value.forwardPort<1024 || value.forwardPort>65535 || value.forwardPort==value.port) value.forwardPort=0;
    value.previous = std::clamp(Wh_GetIntSetting(L"lyrics.previous"), 0, 10);
    value.next = std::clamp(Wh_GetIntSetting(L"lyrics.next"), 0, 10);
    value.size = std::clamp(Wh_GetIntSetting(L"lyrics.size"), 8, 72);
    value.karaoke = Wh_GetIntSetting(L"lyrics.karaoke") != 0;
    value.family = sysstats::ReadStringSetting(L"lyrics.family");
    if (value.family.empty()) value.family = L"Segoe UI";
    value.face = FontStyleOptions(value.family,sysstats::ReadStringSetting(L"lyrics.style"));
    value.inactiveOpacity = std::clamp(Wh_GetIntSetting(L"lyrics.inactiveOpacity"),0,100);
    std::lock_guard guard(lock);
    if (settings.port != value.port) {
        song.reset(); anchor = 0; latestLyrics.reset(); latestProgress.reset();
    }
    if (settings.forwardPort != value.forwardPort) {
        relayDirty = true;
        pending.notify_one();
    }
    settings = std::move(value);
}

static double PlaybackPosition(ULONGLONG clock) {
    if (!playing) return position;
    double elapsed = double(clock-anchor);
    // Repay small packet timing errors gradually; keep the playhead moving forward.
    return position + elapsed + std::clamp(correction,-elapsed*.18,elapsed*.18);
}
// Estimate timing only for synced lines without provider word timestamps.
static void EstimateWordTimes(Line& line, double nextStart) {
    if (line.marker || !line.words.empty() || line.text.empty()) return;
    double end = line.end > line.start ? line.end : nextStart;
    if (nextStart > line.start) end = std::min(end,nextStart);
    if (end <= line.start) return;
    double step = (end-line.start)/line.text.size();
    size_t begin = 0;
    while (begin < line.text.size()) {
        size_t stop = begin+1;
        while (stop < line.text.size() && !iswspace(line.text[stop])) ++stop;
        while (stop < line.text.size() && iswspace(line.text[stop])) ++stop;
        line.words.push_back({line.text.substr(begin,stop-begin),line.start+begin*step,line.start+stop*step});
        begin = stop;
    }
}
static bool Receive(std::string const& path, std::string const& body, int port) {
    auto obj = JsonObject::Parse(winrt::to_hstring(body));
    std::wstring uri;
    auto trackUri = obj.GetNamedValue(L"trackUri",nullptr);
    if (trackUri && trackUri.ValueType() == JsonValueType::String) uri = trackUri.GetString();
    if (obj.GetNamedString(L"source", L"") != L"ivlyrics") return false;
    if (!uri.empty() && !uri.starts_with(L"spotify:")) return false;
    if (path == "/progress") {
        double pos = obj.GetNamedNumber(L"position");
        bool play = obj.GetNamedBoolean(L"isPlaying");
        std::lock_guard guard(lock);
        if (settings.port != port) return false;
        auto clock = GetTickCount64();
        double predicted = anchor ? PlaybackPosition(clock) : pos;
        bool continuous = anchor && playing && play && uri==progressUri && std::abs(predicted-pos)<350;
        position = continuous ? predicted : pos;
        correction = pos-position;
        progressUri = uri;
        playing = play;
        anchor = clock;
        return true;
    }
    auto data = std::make_shared<Song>();
    data->uri = uri;
    auto track = obj.GetNamedObject(L"track");
    auto art = track.GetNamedValue(L"albumArt", nullptr);
    if (art && art.ValueType() == JsonValueType::String) data->art = art.GetString();
    data->duration = track.GetNamedNumber(L"duration",0);
    data->synced = obj.GetNamedBoolean(L"isSynced", true);
    for (auto item : obj.GetNamedArray(L"lyrics")) {
        auto row = item.GetObject();
        Line line{std::wstring(row.GetNamedString(L"text", L"")), row.GetNamedNumber(L"startTime",0), -1, {}};
        auto end = row.GetNamedValue(L"endTime", nullptr);
        if (end && end.ValueType() == JsonValueType::Number) line.end = end.GetNumber();
        if (auto vocals = row.GetNamedObject(L"vocals", nullptr)) {
            if (auto backing = vocals.GetNamedArray(L"background",nullptr))
                for (auto part : backing)
                    if (auto syllables = part.GetObject().GetNamedArray(L"syllables",nullptr))
                        for (auto syllable : syllables)
                            line.vocalEnd = std::max(line.vocalEnd,syllable.GetObject().GetNamedNumber(L"endTime",-1));
            row = vocals.GetNamedObject(L"lead", row);
        }
        if (auto words = row.GetNamedArray(L"syllables", nullptr))
            for (auto value : words) {
                auto w = value.GetObject();
                line.words.push_back({std::wstring(w.GetNamedString(L"text")), w.GetNamedNumber(L"startTime"), w.GetNamedNumber(L"endTime")});
            }
        for (auto const& w : line.words) line.vocalEnd = std::max(line.vocalEnd,w.end);
        data->karaoke |= line.vocalEnd >= 0;
        if (line.vocalEnd < 0) line.vocalEnd = line.end;
        line.end = std::max(line.end,line.vocalEnd);
        auto marker = line.text.find_first_not_of(L" \t\r\n\u00a0\u200b\u200e\u200f\ufeff");
        line.note = marker != std::wstring::npos && line.text.find_first_of(L"\u2669\u266a\u266b\u266c\u266d\u266e\u266f\U0001f3b5\U0001f3b6") != std::wstring::npos &&
            line.text.find_first_not_of(L" \t\r\n\u00a0\u200b\ufe0f\u2669\u266a\u266b\u266c\u266d\u266e\u266f\U0001f3b5\U0001f3b6()[]-.,") == std::wstring::npos;
        line.marker = marker == std::wstring::npos || line.note;
        data->lines.push_back(std::move(line));
    }
    std::stable_sort(data->lines.begin(), data->lines.end(), [](auto& a, auto& b){ return a.start < b.start; });
    if (data->synced) {
        for (size_t i=0; i<data->lines.size(); ++i) {
            double next = i+1<data->lines.size() ? data->lines[i+1].start : data->duration;
            EstimateWordTimes(data->lines[i],next);
        }
    }
    double latestEnd = -1;
    for (auto& line : data->lines) {
        latestEnd = std::max(latestEnd,line.vocalEnd);
        line.vocalEnd = latestEnd;
    }
    std::lock_guard guard(lock);
    if (settings.port != port) return false;
    song = std::move(data);
    return true;
}

// One bounded HTTP request per connection. Only Spotify's origin can submit browser requests.
static void Serve(SOCKET client, int port) {
    DWORD timeout = 700;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, (char*)&timeout, sizeof(timeout));
    std::string request;
    char chunk[8192];
    auto read = [&] {
        int n = recv(client, chunk, sizeof(chunk), 0);
        if (n <= 0 || stopping) return false;
        request.append(chunk, n);
        return true;
    };
    size_t split;
    while ((split = request.find("\r\n\r\n")) == std::string::npos)
        if (request.size() > 16384 || !read()) return;
    std::istringstream headers(request.substr(0,split));
    std::string first, method, path, header, origin;
    std::getline(headers, first);
    std::istringstream(first) >> method >> path;
    size_t length = 0;
    while (std::getline(headers, header)) {
        if (header.ends_with('\r')) header.pop_back();
        auto colon = header.find(':');
        if (colon == std::string::npos) continue;
        auto key = header.substr(0,colon);
        std::transform(key.begin(),key.end(),key.begin(), [](unsigned char c){return std::tolower(c);});
        auto val = header.substr(colon+1);
        val.erase(0,val.find_first_not_of(" \t"));
        if (key == "x-lyrics-relay") return;
        if (key == "origin") origin = val;
        if (key == "content-length") length = std::stoull(val);
    }
    bool ok = (origin.empty() || origin == "https://xpui.app.spotify.com" || origin == "https://open.spotify.com") &&
              (path == "/lyrics" || path == "/progress");
    if (ok && method == "POST") {
        if (length > 4*1024*1024) return;
        while (request.size()-split-4 < length) if (!read()) return;
        auto body = std::make_shared<const std::string>(request.substr(split+4,length));
        ok = Receive(path,*body,port);
        if (ok) {
            std::lock_guard guard(lock);
            if (port == settings.port) {
                if (path == "/lyrics") {
                    latestLyrics = body;
                    lyricsUri = song ? song->uri : L"";
                    if (lyricsUri != progressUri) latestProgress.reset();
                } else {
                    latestProgress = body;
                    if (lyricsUri != progressUri) latestLyrics.reset();
                }
                if (settings.forwardPort) {
                    relayDirty = true;
                    pending.notify_one();
                }
            }
        }
    } else ok = ok && (method == "OPTIONS" || (method == "GET" && path == "/progress"));
    std::string reply = ok ? "HTTP/1.1 200 OK\r\n" : "HTTP/1.1 400 Bad Request\r\n";
    reply += "Access-Control-Allow-Origin: " + (origin.empty() ? std::string("https://xpui.app.spotify.com") : ok ? origin : "null") +
        "\r\nAccess-Control-Allow-Headers: Content-Type\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Private-Network: true\r\nContent-Type: application/json\r\nConnection: close\r\n\r\n{\"protocol\":1}";
    send(client,reply.data(),(int)reply.size(),0);
}
static void Listen() {
    WSADATA startup;
    if (WSAStartup(MAKEWORD(2,2), &startup)) return;
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    while (!stopping) {
        int port;
        { std::lock_guard guard(lock); port = settings.port; }
        SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons((u_short)port);
        BOOL exclusive = TRUE;
        setsockopt(server,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive));
        listening = bind(server,(sockaddr*)&address,sizeof(address)) == 0 && listen(server,8) == 0;
        while (listening && !stopping) {
            { std::lock_guard guard(lock); if (port != settings.port) break; }
            fd_set pending; FD_ZERO(&pending); FD_SET(server,&pending);
            timeval wait{0,250000};
            int ready = select(0,&pending,nullptr,nullptr,&wait);
            if (ready < 0) break;
            if (!ready) continue;
            SOCKET client = accept(server,nullptr,nullptr);
            if (client != INVALID_SOCKET) {
                try { Serve(client,port); } catch (...) {}
                closesocket(client);
            }
        }
        listening = false;
        if (server != INVALID_SOCKET) closesocket(server);
        if (!stopping) Sleep(500);
    }
    winrt::uninit_apartment();
    WSACleanup();
}
static void Stop() {
    std::lock_guard guard(lifecycle);
    { std::lock_guard guard(lock); stopping = true; }
    pending.notify_all();
    if (receiver.joinable()) receiver.join();
    if (forwarder.joinable()) forwarder.join();
}

static std::wstring Build() {
    return std::wstring(L"<Grid>") + AlbumBackdrop() +
        LR"(<Canvas Name="LyricLines" Margin="10,4" IsHitTestVisible="False"/></Grid>)";
}

using namespace winrt::Windows::UI::Xaml::Documents;

struct Segment {
    Grid host;
    TextBlock base, ink;
    CompositeTransform bounce;
    double lastBounce = 0, lastFill = -1;
    RectangleGeometry mask;
    double start, end;
    bool rtl;

};
struct Row {
    Grid host;
    UIElement lyric{nullptr};
    std::vector<Segment> segments;
    std::vector<Border> dots;
    double y = 0, emphasis = 0, opacity = 1, paintedEmphasis = -1;
    std::optional<double> exitY;
    bool placed = false;
};
static TextBlock Label(std::wstring const& text, Settings const& cfg, bool light) {
    TextBlock b;
    auto shade = light ? 26 : 255;
    b.Foreground(mediaw::MakeBrush(255,shade,shade,shade));
    b.FontFamily(FontFamily(cfg.family)); b.FontSize(cfg.size);
    b.FontWeight(cfg.face.weight); b.FontStyle(cfg.face.style); b.FontStretch(cfg.face.stretch);
    b.TextWrapping(TextWrapping::Wrap); b.TextAlignment(TextAlignment::Center); b.Text(text);
    return b;
}
static std::vector<int> LetterBoundaries(std::wstring const& text) {
    int length = static_cast<int>(text.size());
    std::vector<int> boundaries{0};
    std::vector<SCRIPT_ITEM> items(length+2);
    std::vector<SCRIPT_LOGATTR> stops(length);
    int count = 0;
    if (SUCCEEDED(ScriptItemize(text.data(),length,length+1,nullptr,nullptr,items.data(),&count))) {
        for (int i=0; i<count; ++i) {
            int from = items[i].iCharPos, to = items[i+1].iCharPos;
            if (FAILED(ScriptBreak(text.data()+from,to-from,&items[i].a,stops.data()+from))) continue;
            for (int j=std::max(1,from); j<to; ++j)
                if (stops[j].fCharStop && !IS_LOW_SURROGATE(text[j])) boundaries.push_back(j);
        }
    }
    boundaries.push_back(length);
    return boundaries;
}
static void MakeLine(Row& row, Line const& line, Settings const& cfg, bool light, bool synced) {
    if (!cfg.karaoke || !synced || line.words.empty()) {
        row.lyric = Label(line.text,cfg,light);
    } else {
        RichTextBlock text;
        text.TextAlignment(TextAlignment::Center);
        text.FontSize(cfg.size); text.FontFamily(FontFamily(cfg.family));
        text.FontWeight(cfg.face.weight); text.FontStyle(cfg.face.style); text.FontStretch(cfg.face.stretch);
        text.IsTextSelectionEnabled(false);
        Paragraph paragraph;
        size_t cursor = 0;
        auto appendSpace = [&](std::wstring const& space) {
            if (space.empty()) return;
            Run separator;
            separator.Text(space);
            paragraph.Inlines().Append(separator);
        };
        for (size_t i=0;i<line.words.size();++i) {
            auto& w = line.words[i];
            if (w.text.empty()) continue;
            size_t first = 0, last = w.text.size();
            while (first < last && iswspace(w.text[first])) ++first;
            while (last > first && iswspace(w.text[last-1])) --last;
            if (first == last) {
                if (line.text.compare(cursor,first,w.text) == 0) cursor += first;
                appendSpace(w.text);
                continue;
            }
            std::wstring display = w.text.substr(first,last-first);
            std::wstring leading = w.text.substr(0,first);
            size_t match = cursor;
            while (match < line.text.size() && iswspace(line.text[match])) ++match;
            if (line.text.compare(match,display.size(),display) == 0) {
                if (match > cursor) leading = line.text.substr(cursor,match-cursor);
                cursor = match+display.size();
            }
            // Let the paragraph measure and wrap spaces between inline word visuals.
            appendSpace(leading);
            auto trailing = w.text.substr(last);
            if (line.text.compare(cursor,trailing.size(),trailing) == 0) cursor += trailing.size();
            // One inline per timed unit keeps wrapping at word boundaries.
            // Uniscribe caret stops keep combining marks with their base letter.
            auto boundaries = LetterBoundaries(display);
            StackPanel word;
            word.Orientation(Orientation::Horizontal);
            WORD direction{};
            GetStringTypeW(CT_CTYPE2,display.c_str(),1,&direction);
            bool rtl = direction == C2_RIGHTTOLEFT;
            if (rtl) word.FlowDirection(FlowDirection::RightToLeft);
            double step = std::max(1., w.end-w.start)/(boundaries.size()-1);
            for (size_t j=1; j<boundaries.size(); ++j) {
                auto letter = display.substr(boundaries[j-1],boundaries[j]-boundaries[j-1]);
                Segment segment{};
                segment.start = w.start+(j-1)*step;
                segment.end = w.start+j*step;
                segment.rtl = rtl;
                segment.base = Label(letter,cfg,light);
                segment.ink = Label(letter,cfg,light);
                segment.ink.Clip(segment.mask);
                segment.host.RenderTransformOrigin({.5,.8});
                segment.host.RenderTransform(segment.bounce);
                segment.host.Children().Append(segment.base);
                segment.host.Children().Append(segment.ink);
                word.Children().Append(segment.host);
                row.segments.push_back(std::move(segment));
            }
            InlineUIContainer span;
            span.Child(word);
            paragraph.Inlines().Append(span);
            appendSpace(trailing);
        }
        text.Blocks().Append(paragraph);
        row.lyric = text;
    }
    row.host.Children().Append(row.lyric);
}

static void MakeWave(Row& row, Settings const& cfg, bool light) {
    StackPanel wave; wave.Orientation(Orientation::Horizontal);
    wave.HorizontalAlignment(HorizontalAlignment::Center); wave.VerticalAlignment(VerticalAlignment::Center);
    wave.Spacing(cfg.size*.1); row.host.MinHeight(cfg.size*1.35);
    for (int i=0;i<5;++i) {
        Border dot; double size = cfg.size*.14;
        dot.Width(size); dot.Height(size); dot.CornerRadius({size,size,size,size});
        dot.Background(light ? mediaw::MakeBrush(255,26,26,26) : mediaw::MakeBrush(255,255,255,255));
        dot.RenderTransformOrigin({.5,.5}); dot.RenderTransform(CompositeTransform());
        wave.Children().Append(dot); row.dots.push_back(dot);
    }
    row.host.Children().Append(wave);
}

static bool IsLyricGap(double now, double end, double next) {
    return end >= 0 && now >= end && now < next && next-end > 500;
}

static double SmoothMotion(double phase) {
    double t = std::clamp(phase, 0., 1.);
    return t*t*(3.-2.*t);
}

static double LetterJump(double elapsed, double duration) {
    // The fill follows the exact timestamp. Give even short glyphs a visible arc.
    double rise = std::clamp(duration*.65, 65., 145.);
    double peak = std::max(rise, duration*.72);
    if (elapsed < rise) return SmoothMotion(elapsed/rise);
    if (elapsed < peak) return 1.;
    return 1.-SmoothMotion((elapsed-peak)/165.);
}

static void BounceLetter(Segment& seg, double now, double size, double emphasis) {
    double strength = LetterJump(now-seg.start,seg.end-seg.start)*emphasis;
    if (strength == seg.lastBounce) return;
    seg.lastBounce = strength;
    seg.bounce.TranslateY(-size*.22*strength);
    seg.bounce.ScaleX(1.+.065*strength);
    seg.bounce.ScaleY(1.+.12*strength);
}
static void Paint(Row& row, double now, ULONGLONG clock, double size) {
    for (auto& seg : row.segments) {
        double t = std::clamp((now-seg.start)/std::max(1.,seg.end-seg.start),0.,1.);
        BounceLetter(seg,now,size,row.emphasis);
        if (seg.lastFill == t) continue;
        double width = seg.host.ActualWidth();
        if (width <= 0 || seg.host.ActualHeight() <= 0) continue;
        seg.lastFill = t;
        double fill = width*t;
        seg.mask.Rect({float(seg.rtl ? width-fill : 0),0,float(fill),float(seg.host.ActualHeight())});
    }
    for (size_t i=0;i<row.dots.size();++i) {
        auto& dot = row.dots[i];
        double wave = .5-.5*std::cos(6.2831853*((clock%790)/790.-i*.1));
        auto transform = dot.RenderTransform().as<CompositeTransform>();
        transform.TranslateY(size*(.15-.3*wave));
        transform.ScaleX(.7+.3*wave); transform.ScaleY(.7+.3*wave);
        dot.Opacity(.38+.62*wave);
    }
}

static void Wire(FrameworkElement const& root) {
    { std::lock_guard guard(lifecycle);
      if (!stopping && !receiver.joinable()) {
          forwarder = std::thread(RelayLoop);
          receiver = std::thread(Listen);
      }
    }
    const bool embedded = static_cast<bool>(root.FindName(L"MusicArt"));
    DispatcherTimer timer; timer.Interval(std::chrono::milliseconds(16));
    auto weak = winrt::make_weak(root);
    timer.Tick([weak, embedded, rows=std::map<int,Row>(), lastSong=std::shared_ptr<const Song>(),
                signature=std::wstring(), lastArt=std::wstring(), lastLight=-1, previousActive=-3, previousPosition=0., tick=ULONGLONG{}]
               (auto const&, auto const&) mutable {
        try {
            auto root = weak.get(); if (!root || !root.IsLoaded()) return;
            Settings cfg; std::shared_ptr<const Song> current;
            double now = 0; bool play = false;
            ULONGLONG clock;
            { std::lock_guard guard(lock); clock=GetTickCount64(); cfg=settings;
              if (song && anchor && clock >= anchor && clock-anchor < 8000 && progressUri == song->uri) {
                  current=song; play=playing; now=PlaybackPosition(clock);
              }
            }
            bool light = root.ActualTheme()==ElementTheme::Light;
            auto panel = Get<Canvas>(root,L"LyricLines");
            double width=panel.ActualWidth(), height=panel.ActualHeight();
            if (width<=0 || height<=0) return;
            if (embedded) {
                cfg.previous = cfg.next = 1;
                cfg.size = std::min(cfg.size, 16);
            }
            std::wstring art=current ? current->art : L"";
            if (!art.starts_with(L"https://i.scdn.co/") && !art.starts_with(L"https://image-cdn-ak.spotifycdn.com/")) art.clear();
            if (!embedded && (light!=lastLight || art!=lastArt)) {
                auto bg=Get<Border>(root,L"MusicBg");
                if (art.empty()) bg.Background(light ? mediaw::MakeBrush(255,243,243,243) : mediaw::MakeBrush(255,43,43,43));
                else {
                    BitmapImage image; image.DecodePixelType(DecodePixelType::Logical); image.DecodePixelWidth(24);
                    image.UriSource(Windows::Foundation::Uri(art));
                    ImageBrush brush; brush.ImageSource(image); brush.Stretch(Stretch::UniformToFill); bg.Background(brush);
                }
                Get<Border>(root,L"MusicBgTint").Background(light ? mediaw::MakeBrush(art.empty()?0:0xB0,255,255,255)
                                                                   : mediaw::MakeBrush(art.empty()?0:0x99,0,0,0));
                lastArt=art; lastLight=light;
            }
            std::wostringstream key; key<<cfg.family<<L','<<cfg.face.weight.Weight<<L','<<int(cfg.face.style)<<L','<<int(cfg.face.stretch)<<L','<<cfg.size<<L','<<cfg.karaoke<<L','<<light;
            if (current!=lastSong || key.str()!=signature) {
                panel.Children().Clear(); rows.clear(); signature=key.str(); lastSong=current; tick=0;
            }
            RectangleGeometry clip=panel.Clip() ? panel.Clip() : RectangleGeometry();
            clip.Rect({0,0,float(width),float(height)}); if (!panel.Clip()) panel.Clip(clip);
            int count=current ? int(current->lines.size()) : 0;
            int index=-1; bool gap=false, idle=!play || !count;
            if (!idle) {
                auto& lines=current->lines;
                index=current->synced ? int(std::upper_bound(lines.begin(),lines.end(),now,
                    [](double t,Line const& l){return t<l.start;})-lines.begin())-1 : 0;
                double next=index+1<count ? lines[index+1].start : current->duration;
                double end=index<0 ? 0 : lines[index].end;
                bool marker = index>=0 && lines[index].marker;
                if (index<0 || marker) {
                    double start = marker ? lines[index].start : 0.;
                    if (next<=start && marker) next=lines[index].end;
                    gap=current->synced && (marker && lines[index].note ?
                        now>=start && now<next : IsLyricGap(now,start,next));
                } else if (current->synced && current->karaoke && lines[index].vocalEnd>=0 &&
                           (index+1==count || !lines[index+1].marker)) {
                    gap=IsLyricGap(now,lines[index].vocalEnd+2500.,next);
                }
                idle=(index<0 && !gap) || (index+1==count && !gap &&
                     (next>0 ? now>=next : end>=0 && now>=end));
            }
            // Even keys are lyric lines. An odd key is the break immediately after its line.
            constexpr int waiting=-3;
            int active=idle ? waiting : index*2+(gap?1:0);
            std::vector<int> visible;
            if (idle) visible.push_back(waiting);
            else {
                int first=std::max(0,index-cfg.previous+(gap?1:0));
                for(int i=first;i<count && i<=index+cfg.next;++i) visible.push_back(i*2);
                if(gap) visible.insert(std::lower_bound(visible.begin(),visible.end(),active),active);
            }
            bool scroll = tick && !idle && previousActive!=waiting && active!=previousActive;
            bool forward = active>previousActive;
            // Restrict the extra fading slot to adjacent rows during continuous playback.
            bool autoPush = scroll && forward && active-previousActive<=2 &&
                std::abs((now-previousPosition)-double(clock-tick))<100.;
            previousPosition=now;
            previousActive=active;
            double blend=tick ? 1-std::exp(-double(clock-tick)/145.) : 1;
            tick=clock;
            int extraTopLine = visible.front() - (visible.front()%2 ? 1 : 2);
            constexpr double rowSpacing = 3.;
            double y=0, center=0;
            std::map<int,double> positions;
            for(int id:visible) {
                auto [it,added]=rows.try_emplace(id); auto& row=it->second;
                if(added) {
                    if(id==waiting) {
                        auto label=Label(L"Waiting",cfg,light); label.FontSize(10); label.Opacity(.65);
                        row.host.Children().Append(label);
                    } else if(id%2) MakeWave(row,cfg,light);
                    else MakeLine(row,current->lines[id/2],cfg,light,current->synced);
                    panel.Children().Append(row.host);
                }
                row.host.Width(width); row.host.Measure({float(width),100000});
                double h=row.host.DesiredSize().Height;
                positions[id]=y; if(id==active) center=y+h*.5; y+=h+rowSpacing;
            }
            for(auto it=rows.begin();it!=rows.end();) {
                int id=it->first; auto& row=it->second;
                bool shown=positions.contains(id);
                double target=shown ? positions[id]+height*.5-center : id<active ? -row.host.DesiredSize().Height-4 : height+4;
                bool wave = !row.dots.empty();
                double stride = row.host.DesiredSize().Height + rowSpacing;
                if (shown) row.exitY.reset();
                else if (autoPush && row.lyric && id==extraTopLine && !row.exitY)
                    row.exitY = row.y-stride;
                if (row.exitY) target = *row.exitY;
                if (wave && !shown) target = row.y;
                bool finished = wave ? row.emphasis < .005 : idle || id==waiting || (row.opacity<.005 && std::abs(row.y-target)<1);
                if (autoPush && row.exitY && id<extraTopLine) finished=true;
                if(!shown && finished) {
                    uint32_t at; if(panel.Children().IndexOf(row.host,at)) panel.Children().RemoveAt(at);
                    it=rows.erase(it); continue;
                }
                double emphasis=id==active ? 1. : 0.;
                if(!row.placed) {
                    bool entering = scroll && row.lyric;
                    row.y = target;
                    if (entering) row.y = autoPush ? target+stride :
                        (forward ? height+4 : -row.host.DesiredSize().Height-4);
                    row.opacity = entering ? 0. : 1.;
                    row.emphasis=blend==1 ? emphasis : 0.; row.placed=true;
                }
                row.y+=(target-row.y)*blend; row.emphasis+=(emphasis-row.emphasis)*blend;
                Canvas::SetTop(row.host,row.y);
                if(row.lyric) {
                    row.opacity += ((shown ? 1. : 0.)-row.opacity)*blend;
                    row.host.Opacity(row.opacity*std::lerp(cfg.inactiveOpacity/100.,1.,row.emphasis));
                    if (row.emphasis < .005) row.emphasis = 0;
                    if (row.emphasis > .995) row.emphasis = 1;
                    if (row.paintedEmphasis != row.emphasis) {
                        row.paintedEmphasis = row.emphasis;
                        for (auto& segment : row.segments) {
                            if (row.emphasis <= .01 && segment.lastBounce != 0) BounceLetter(segment,now,cfg.size,0);
                            segment.base.Opacity(1.-.48*row.emphasis);
                            segment.ink.Opacity(row.emphasis);
                        }
                    }
                }
                if(!row.dots.empty()) row.host.Opacity(row.emphasis);
                if(wave || id==active || row.emphasis>.01) Paint(row,now,clock,cfg.size);
                ++it;
            }
        } catch (...) {}
    });
    root.Loaded([timer](auto&&,auto&&){timer.Start();});
    root.Unloaded([timer](auto&&,auto&&){timer.Stop();});
    if(root.IsLoaded()) timer.Start();
}
} // namespace lyrics
// Direct actions used by the Quick Toggle tile. Queries run off the XAML thread.
namespace quicktoggle {
enum Action { Wifi, Bluetooth, Output, Night, Flight, Theme, Power, Bin, Mute, Count };
const wchar_t* const names[] = {L"Wi-Fi", L"Bluetooth", L"Audio output", L"Night light",
                                L"Airplane", L"Dark mode", L"Power plan", L"Recycle Bin", L"Mute"};
const wchar_t* const icons[] = {L"\uE701",L"\uE702",L"\uE767",L"\uE706",L"\uE709",L"\uE708",L"\uE945",L"\uE74D",L"\uE74F"};
struct State { bool active; std::wstring detail; bool enabled = true; };

static State RadioAction(Action a, bool change) {
    using namespace Windows::Devices::Radios;
    auto kind = a == Wifi ? RadioKind::WiFi : RadioKind::Bluetooth;
    std::vector<Radio> devices;
    bool on = false;
    for (auto radio : Radio::GetRadiosAsync().get()) {
        if (radio.Kind() != kind || radio.State() == RadioState::Disabled ||
            radio.State() == RadioState::Unknown) continue;
        devices.push_back(radio);
        on |= radio.State() == RadioState::On;
    }
    if (devices.empty()) return {false,L"Unavailable",false};
    if (change) {
        for (auto& radio : devices)
            if (radio.SetStateAsync(on ? RadioState::Off : RadioState::On).get() != RadioAccessStatus::Allowed)
                throw hresult_access_denied();
        on = !on;
    }
    return {on,on ? L"On" : L"Off"};
}

// Private Windows interfaces. Request the specific interface version before calling it.
struct RadioManager : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Supported(DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Instances(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetState(int*,int*,DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetState(int) = 0;
};
static State Airplane(bool change) {
    com_ptr<RadioManager> manager;
    check_hresult(CoCreateInstance(guid(L"{581333F6-28DB-41BE-BC7A-FF201F12F3F6}"),nullptr,CLSCTX_LOCAL_SERVER,
        guid(L"{DB3AFBFB-08E6-46C6-AA70-BF9A34C30AB7}"),manager.put_void()));
    int radios, switchState; DWORD reason;
    check_hresult(manager->GetState(&radios,&switchState,&reason));
    if (change) { radios = !radios; check_hresult(manager->SetState(radios)); }
    return {!radios,radios ? L"Off" : L"On"};
}
struct AudioPolicy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(LPCWSTR, ERole) = 0;
};
static std::wstring DeviceId(IMMDevice* device) {
    LPWSTR id = nullptr;
    check_hresult(device->GetId(&id));
    std::wstring value(id); CoTaskMemFree(id); return value;
}
static State Audio(bool change) {
    com_ptr<IMMDeviceEnumerator> enumerator;
    check_hresult(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(enumerator.put())));
    com_ptr<IMMDevice> current;
    check_hresult(enumerator->GetDefaultAudioEndpoint(eRender,eConsole,current.put()));
    com_ptr<IMMDeviceCollection> devices;
    check_hresult(enumerator->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,devices.put()));
    UINT count; check_hresult(devices->GetCount(&count));
    if (change && count > 1) {
        auto currentId = DeviceId(current.get());
        for (UINT i=0;i<count;++i) {
            com_ptr<IMMDevice> device;
            check_hresult(devices->Item(i,device.put()));
            if (DeviceId(device.get()) != currentId) continue;
            current = nullptr;
            check_hresult(devices->Item((i+1)%count,current.put()));
            auto id = DeviceId(current.get());
            com_ptr<AudioPolicy> policy;
            check_hresult(CoCreateInstance(guid(L"{870AF99C-171D-4F9E-AF0D-E63DF40C2BC9}"),nullptr,
                CLSCTX_ALL,guid(L"{F8679F50-850A-41CF-9C72-430F290290C8}"),policy.put_void()));
            for (auto role : {eConsole,eMultimedia,eCommunications})
                check_hresult(policy->SetDefaultEndpoint(id.c_str(),role));
            break;
        }
    }
    com_ptr<IPropertyStore> properties;
    check_hresult(current->OpenPropertyStore(STGM_READ,properties.put()));
    PROPVARIANT value{};
    check_hresult(properties->GetValue(PKEY_Device_FriendlyName,&value));
    std::wstring name = value.vt == VT_LPWSTR ? value.pwszVal : L"Audio output";
    PropVariantClear(&value);
    return {false,name,count > 1};
}
static State Plan(bool change) {
    GUID* scheme = nullptr;
    check_win32(PowerGetActiveScheme(nullptr,&scheme));
    GUID current = *scheme; LocalFree(scheme);
    std::vector<GUID> plans;
    for (ULONG index=0;;++index) {
        GUID id; DWORD size = sizeof(id);
        auto err = PowerEnumerate(nullptr,nullptr,nullptr,ACCESS_SCHEME,index,(BYTE*)&id,&size);
        if (err == ERROR_NO_MORE_ITEMS) break;
        check_win32(err); plans.push_back(id);
    }
    if (change && plans.size()>1) {
        auto it = std::find(plans.begin(),plans.end(),current);
        if (it == plans.end() || ++it == plans.end()) it = plans.begin();
        current = *it; check_win32(PowerSetActiveScheme(nullptr,&current));
    }
    wchar_t name[256]{}; DWORD bytes = sizeof(name);
    check_win32(PowerReadFriendlyName(nullptr,&current,nullptr,nullptr,(BYTE*)name,&bytes));
    return {false,name,plans.size()>1};
}
static State Appearance(bool change) {
    constexpr auto key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    DWORD light=1, size=sizeof(light);
    auto err=RegGetValueW(HKEY_CURRENT_USER,key,L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
    if (err != ERROR_FILE_NOT_FOUND) check_win32(err);
    if (change) {
        light=!light;
        for (auto name : {L"SystemUsesLightTheme",L"AppsUseLightTheme"})
            check_win32(RegSetKeyValueW(HKEY_CURRENT_USER,key,name,REG_DWORD,&light,sizeof(light)));
        DWORD_PTR result;
        SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)L"ImmersiveColorSet",
                            SMTO_ABORTIFHUNG,100,&result);
    }
    return {!light,light ? L"Light" : L"Dark"};
}
static void AppendVarint(std::vector<BYTE>& bytes, uint64_t v) {
    while (v>=128) { bytes.push_back((v & 127)|128); v >>= 7; }
    bytes.push_back((BYTE)v);
}
static State NightLight(bool change) {
    // Windows 11 CloudStore CompactBinary v1. Reject unfamiliar envelopes.
    constexpr auto key=LR"(Software\Microsoft\Windows\CurrentVersion\CloudStore\Store\DefaultAccount\Current\default$windows.data.bluelightreduction.bluelightreductionstate\windows.data.bluelightreduction.bluelightreductionstate)";
    BYTE data[128]; DWORD size=sizeof(data);
    check_win32(RegGetValueW(HKEY_CURRENT_USER,key,L"Data",RRF_RT_REG_BINARY,nullptr,data,&size));
    const BYTE prefix[]={0x43,0x42,1,0,10,2,1,0,0x2a,6};
    if (size<25 || memcmp(data,prefix,sizeof(prefix))) throw hresult_invalid_argument();
    unsigned pos=sizeof(prefix), shift=0; uint64_t stamp=0;
    for (;;) {
        if (pos>=size || shift>56) throw hresult_invalid_argument();
        BYTE b=data[pos++]; stamp|=uint64_t(b&127)<<shift;
        if (!(b&128)) break;
        shift+=7;
    }
    const BYTE wrapper[]={0x2a,0x2b,0x0e}, header[]={0x43,0x42,1,0};
    if (pos+11>size || memcmp(data+pos,wrapper,3) || data[pos+3]!=size-pos-7 ||
        memcmp(data+pos+4,header,4) || memcmp(data+size-4,"\0\0\0",4))
        throw hresult_invalid_argument();
    unsigned field=pos+8;
    bool on=data[field]==0x10 && data[field+1]==0;
    if (on) field+=2;
    if (field+3<=size-4 && data[field]==0xd0 && data[field+1]==10 && data[field+2]==2) field+=3;
    if (field+2<size-4 && data[field]==0xc6 && data[field+1]==20) {
        field+=2;
        while (field<size-4 && (data[field++]&128)) {}
    }
    if (field!=size-4) throw hresult_invalid_argument();
    if (change) {
        FILETIME ft; GetSystemTimeAsFileTime(&ft);
        uint64_t now=(uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime;
        std::vector<BYTE> inner(header,header+4);
        if (!on) inner.insert(inner.end(),{0x10,0});
        inner.insert(inner.end(),{0xd0,10,2,0xc6,20});
        AppendVarint(inner,now); inner.push_back(0);
        std::vector<BYTE> record(prefix,prefix+sizeof(prefix));
        AppendVarint(record,std::max<uint64_t>(stamp+1,now/10000000-11644473600ULL));
        record.insert(record.end(),wrapper,wrapper+3);
        record.push_back((BYTE)inner.size()); record.insert(record.end(),inner.begin(),inner.end());
        record.insert(record.end(),3,0);
        check_win32(RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Data",REG_BINARY,record.data(),(DWORD)record.size()));
        on=!on;
    }
    return {on,on ? L"On" : L"Off"};
}
static State Run(Action a,bool change) {
    switch (a) {
    case Wifi: case Bluetooth: return RadioAction(a,change);
    case Output: return Audio(change);
    case Night: return NightLight(change);
    case Flight: return Airplane(change);
    case Theme: return Appearance(change);
    case Power: return Plan(change);
    case Mute: {
        com_ptr<IMMDeviceEnumerator> devices;
        check_hresult(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(devices.put())));
        com_ptr<IMMDevice> device;
        check_hresult(devices->GetDefaultAudioEndpoint(eRender,eConsole,device.put()));
        com_ptr<IAudioEndpointVolume> volume;
        check_hresult(device->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_INPROC_SERVER,nullptr,volume.put_void()));
        BOOL muted;
        check_hresult(volume->GetMute(&muted));
        if (change) { muted=!muted; check_hresult(volume->SetMute(muted,nullptr)); }
        return {bool(muted),muted ? L"On" : L"Off"};
    }
    default:
        if (change) check_hresult(SHEmptyRecycleBinW(nullptr,nullptr,SHERB_NOCONFIRMATION|SHERB_NOPROGRESSUI|SHERB_NOSOUND));
        SHQUERYRBINFO info{sizeof(info)};
        check_hresult(SHQueryRecycleBinW(nullptr,&info));
        return {false,std::to_wstring(info.i64NumItems)+L" items",info.i64NumItems>0};
    }
}
static std::wstring Build() {
    return LR"(<Grid Background="#20888888" CornerRadius="8"><Grid Name="Actions" Margin="6"/></Grid>)";
}
struct View {
    weak_ref<Grid> grid;
    bool busy=false;
    bool radioAccessGranted=false;
    Action pending=Count;
    ULONGLONG confirmUntil=0;
};
static void ShowSelection(Grid const& labels, std::wstring const& selected) {
    using namespace Media::Animation;
    auto caption=labels.Children().GetAt(0).as<TextBlock>();
    auto feedback=labels.Children().GetAt(1).as<TextBlock>();
    feedback.Text(selected);
    Storyboard fade;
    for (bool overlay : {false,true}) {
        DoubleAnimationUsingKeyFrames transition;
        for (auto [ms,opacity] : {std::pair{0,0.0},{180,1.0},{2580,1.0},{2800,0.0}}) {
            LinearDoubleKeyFrame key;
            key.KeyTime({std::chrono::milliseconds(ms)});
            key.Value(overlay ? opacity : 1-opacity);
            transition.KeyFrames().Append(key);
        }
        Storyboard::SetTarget(transition,overlay ? feedback : caption);
        Storyboard::SetTargetProperty(transition,L"Opacity");
        fade.Children().Append(transition);
    }
    fade.Begin();
}
static fire_and_forget Refresh(std::shared_ptr<View> view, Action action=Count) {
    if (view->busy) {
        if (action!=Count) view->pending=action;
        co_return;
    }
    view->busy=true;
    try {
        apartment_context ui;
        bool failed=false;
        if ((action==Wifi || action==Bluetooth) && !view->radioAccessGranted) {
            using namespace Windows::Devices::Radios;
            try { view->radioAccessGranted=(co_await Radio::RequestAccessAsync())==RadioAccessStatus::Allowed; }
            catch (...) {}
            failed=!view->radioAccessGranted;
        }
        co_await resume_background();
        State states[Count];
        if (action!=Count && !failed) try { Run(action,true); } catch (...) { failed=true; }
        for (int i=0;i<Count;++i) {
            try { states[i]=Run((Action)i,false); }
            catch (...) { states[i]={false,L"Unavailable",false}; }
        }
        co_await ui;
        if (auto grid=view->grid.get()) for (int i=0;i<Count;++i) {
            auto button=grid.Children().GetAt(i).as<Button>();
            auto stack=button.Content().as<StackPanel>();
            auto badge=stack.Children().GetAt(0).as<Border>();
            auto labels=stack.Children().GetAt(1).as<Grid>();
            auto label=labels.Children().GetAt(0).as<TextBlock>();
            auto& state=states[i];
            bool confirm=i==Bin && GetTickCount64()<view->confirmUntil;
            std::wstring detail=std::wstring(names[i])+L" — "+state.detail;
            if (failed && i==action) detail=L"Could not change "+std::wstring(names[i]);
            if (confirm) detail=L"Click again to empty Recycle Bin";
            badge.Child().as<FontIcon>().Glyph(confirm ? L"\uE8FB" : icons[i]);
            label.Text(confirm ? L"Empty bin?" : names[i]);
            button.IsEnabled(state.enabled);
            if (i==action && !failed && (action==Output || action==Power)) ShowSelection(labels,state.detail);
            auto fill=Media::SolidColorBrush(state.active ?
                Windows::UI::ViewManagement::UISettings().GetColorValue(Windows::UI::ViewManagement::UIColorType::Accent) :
                Windows::UI::Color{55,128,128,128});
            badge.Tag(fill);
            bool square=grid.ColumnDefinitions().Size()==3;
            badge.Background(square ? nullptr : fill);
            button.Background(square ? fill : Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
            Automation::AutomationProperties::SetName(button,detail);
            ToolTipService::SetToolTip(button,box_value(hstring(detail)));
        }
    } catch (...) {}
    view->busy=false;
    auto pending=view->pending;
    view->pending=Count;
    if (pending!=Count && view->grid.get()) Refresh(view,pending);
}
static void Arrange(Grid const& grid,double width,double height) {
    bool wide=width>1.5*kTile, tall=height>1.5*kTile, square=wide && tall;
    int visible=square ? Count : wide || tall ? 8 : 4;
    int cols=square ? 3 : wide ? 4 : 2, rows=visible/cols;
    grid.ColumnDefinitions().Clear(); grid.RowDefinitions().Clear();
    for (int i=0;i<cols;++i) grid.ColumnDefinitions().Append(ColumnDefinition());
    for (int i=0;i<rows;++i) grid.RowDefinitions().Append(RowDefinition());
    const double cellWidth=width/cols, cellHeight=height/rows;
    const double side=std::max(1.0,square ? std::min(cellWidth,cellHeight)-8 : std::min({cellWidth-4,cellHeight-22,46.0}));
    for (int i=0;i<Count;++i) {
        auto button=grid.Children().GetAt(i).as<Button>();
        button.Visibility(i<visible ? Visibility::Visible : Visibility::Collapsed);
        if (i>=visible) continue;
        Grid::SetColumn(button,i%cols); Grid::SetRow(button,i/cols);
        auto stack=button.Content().as<StackPanel>();
        auto badge=stack.Children().GetAt(0).as<Border>();
        auto labels=stack.Children().GetAt(1).as<Grid>();
        if (square) button.ClearValue(Control::BorderThicknessProperty());
        else button.BorderThickness({0,0,0,0});
        button.Width(square ? side : std::max(1.0,cellWidth-2));
        button.Height(square ? side : side+22);
        button.CornerRadius({7,7,7,7});
        double diameter=square ? 22 : side;
        badge.Width(diameter); badge.Height(diameter);
        double r=diameter/2;
        badge.CornerRadius({r,r,r,r});
        auto fill=badge.Tag().try_as<Media::SolidColorBrush>();
        badge.Background(square ? nullptr : fill);
        button.Background(square ? fill : Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        labels.Width(std::max(1.0,button.Width()-(square ? 4 : 0)));
        labels.Margin({0,square ? 6.0 : 3.0,0,0});
    }
}
static void Wire(FrameworkElement const& el) {
    auto grid=el.FindName(L"Actions").as<Grid>();
    auto view=std::make_shared<View>(); view->grid=make_weak(grid);
    for (int i=0;i<Count;++i) {
        Button b; b.MinWidth(0); b.MinHeight(0); b.Padding({0,0,0,0}); b.IsEnabled(false);
        b.HorizontalAlignment(HorizontalAlignment::Center); b.VerticalAlignment(VerticalAlignment::Center);
        StackPanel stack;
        FontIcon icon; icon.FontFamily(Media::FontFamily(L"Segoe MDL2 Assets")); icon.Glyph(icons[i]); icon.FontSize(16);
        Border badge; badge.HorizontalAlignment(HorizontalAlignment::Center); badge.Child(icon);
        Grid labels;
        for (bool overlay : {false,true}) {
            TextBlock label;
            label.FontSize(11); label.TextAlignment(TextAlignment::Center);
            label.TextTrimming(TextTrimming::CharacterEllipsis);
            if (overlay) label.Opacity(0); else label.Text(names[i]);
            labels.Children().Append(label);
        }
        stack.Children().Append(badge); stack.Children().Append(labels); b.Content(stack);
        b.Click([view,i](auto const& sender,auto&&) {
            if (i==Bin && GetTickCount64()>=view->confirmUntil) {
                view->confirmUntil=GetTickCount64()+4000;
                auto b=sender.template as<Button>();
                b.Content().template as<StackPanel>().Children().GetAt(0).template as<Border>().Child().template as<FontIcon>().Glyph(L"\uE8FB");
                Automation::AutomationProperties::SetName(b,L"Click again to empty Recycle Bin");
                ToolTipService::SetToolTip(b,box_value(L"Click again to empty Recycle Bin"));
                return;
            }
            view->confirmUntil=0;
            Refresh(view,(Action)i);
        });
        grid.Children().Append(b);
    }
    grid.SizeChanged([](auto const& sender,SizeChangedEventArgs const& e) {
        Arrange(sender.template as<Grid>(),e.NewSize().Width,e.NewSize().Height);
    });
    DispatcherTimer timer; timer.Interval(std::chrono::seconds(4));
    timer.Tick([view](auto&&,auto&&){ Refresh(view); });
    grid.Loaded([view,timer](auto&&,auto&&){ Refresh(view); timer.Start(); });
    grid.Unloaded([view,timer](auto&&,auto&&){ timer.Stop(); view->confirmUntil=0; });
    if (grid.IsLoaded()) { Refresh(view); timer.Start(); }
}
} // namespace quicktoggle

// The shell exposes pin state through WindowsUdk. Use its versioned interface IDs
// and retain public clipboard functionality when the shell contract is unavailable.
namespace clipboardhistory {
struct ShellItem : Windows::Foundation::IInspectable {
    using IInspectable::IInspectable;
};
struct ShellItemInterface {};
}
namespace winrt::impl {
template<> struct category<clipboardhistory::ShellItem> { using type = class_category; };
template<> struct category<clipboardhistory::ShellItemInterface> { using type = interface_category; };
template<> struct default_interface<clipboardhistory::ShellItem> { using type = clipboardhistory::ShellItemInterface; };
template<> inline constexpr auto& name_v<clipboardhistory::ShellItem> = L"WindowsUdk.ApplicationModel.DataTransfer.ClipboardHistoryItem";
template<> inline constexpr guid guid_v<clipboardhistory::ShellItemInterface>{0x38408219,0xbb82,0x5c3d,{0x80,0x3e,0x2a,0x99,0x0f,0x51,0x08,0x5f}};
}
namespace clipboardhistory {
using namespace Windows::ApplicationModel::DataTransfer;
using Windows::Foundation::IAsyncAction;
using Windows::Foundation::IAsyncOperation;
using ShellItems = Windows::Foundation::Collections::IVectorView<ShellItem>;

struct ShellItemAbi : ::IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Id(GUID*) = 0;
    virtual HRESULT STDMETHODCALLTYPE DateCopied(INT64*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Origin(int*) = 0;
    virtual HRESULT STDMETHODCALLTYPE DataPackage(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsPinned(bool*) = 0;
    virtual HRESULT STDMETHODCALLTYPE CanPinUnpin(bool*) = 0;
};
struct ShellHistory : ::IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Items(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Select(GUID,int,void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Delete(GUID,bool,bool,void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Pin(GUID,void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Unpin(GUID,void**) = 0;
};
struct ShellStatics : ::IInspectable {
    virtual HRESULT STDMETHODCALLTYPE IsSupported(bool*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Current(ShellHistory**) = 0;
};
static com_ptr<ShellHistory> OpenShell() {
    constexpr GUID iid{0x00350444,0xd4af,0x581c,{0x93,0x04,0x5e,0x6f,0xca,0x39,0x29,0x89}};
    com_ptr<ShellStatics> factory;
    com_ptr<ShellHistory> shell;
    hstring name(L"WindowsUdk.ApplicationModel.DataTransfer.ClipboardHistory");
    if (SUCCEEDED(WINRT_IMPL_RoGetActivationFactory(get_abi(name),iid,factory.put_void())))
        factory->Current(shell.put());
    return shell;
}

static std::wstring Build() {
    return LR"X(<Border Background="#20888888" BorderThickness="1" BorderBrush="#10000000" CornerRadius="8" Padding="6"><Grid>
<Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition Height="*"/></Grid.RowDefinitions>
<Grid Margin="2,0,0,6"><TextBlock Text="Clipboard" FontSize="13" VerticalAlignment="Center"/><Button Name="Clear" Content="Clear all" HorizontalAlignment="Right" FontSize="11" Padding="6,2" MinWidth="0" MinHeight="0"/></Grid>
<Grid Grid.Row="1" Name="HistoryViewport"><ScrollViewer HorizontalScrollBarVisibility="Disabled" VerticalScrollBarVisibility="Auto"><StackPanel Name="Cards" Spacing="6"/></ScrollViewer></Grid>
<TextBlock Grid.Row="1" Name="Status" Text="Loading clipboard history…" FontSize="12" TextWrapping="Wrap" IsHitTestVisible="False"/></Grid></Border>)X";
}
static const wchar_t* cardMarkup = LR"X(<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Height="78" CornerRadius="6">
<Button Name="Delete" Content="&#xE74D;" FontFamily="Segoe Fluent Icons" Width="54" HorizontalAlignment="Right" VerticalAlignment="Stretch" Visibility="Collapsed" AutomationProperties.Name="Delete" ToolTipService.ToolTip="Delete"/>
<Grid Name="Face" CornerRadius="6" Background="{ThemeResource SystemControlBackgroundChromeMediumLowBrush}">
<Grid.RenderTransform><TranslateTransform/></Grid.RenderTransform>
<Button Name="Select" Background="#18888888" HorizontalAlignment="Stretch" VerticalAlignment="Stretch" HorizontalContentAlignment="Stretch" VerticalContentAlignment="Center" Padding="9,4,36,4"><Grid><TextBlock Name="Preview" Text="Clipboard item" FontSize="13" MaxLines="3" TextWrapping="Wrap" TextTrimming="CharacterEllipsis"/><Image Name="Thumbnail" MaxHeight="68" HorizontalAlignment="Left" Stretch="Uniform"/></Grid></Button>
<Button Name="More" Content="&#xE712;" AutomationProperties.Name="More options" ToolTipService.ToolTip="More options" HorizontalAlignment="Right" VerticalAlignment="Top" Margin="2" Width="30" Height="30" MinWidth="0" MinHeight="0" Padding="0" FontSize="13" FontFamily="Segoe Fluent Icons" Background="Transparent" BorderThickness="0"/>
<Button Name="Pin" HorizontalAlignment="Right" VerticalAlignment="Bottom" Margin="2" Width="30" Height="30" MinWidth="0" MinHeight="0" Padding="0" FontSize="14" FontFamily="Segoe Fluent Icons" Background="Transparent" BorderThickness="0" Visibility="Collapsed"/>
 </Grid><Border Name="HoverOutline" CornerRadius="6" BorderThickness="1" BorderBrush="{ThemeResource SystemControlForegroundBaseHighBrush}" Opacity="0" IsHitTestVisible="False"/></Grid>)X";

struct View {
    weak_ref<FrameworkElement> root;
    com_ptr<ShellHistory> shell;
    bool busy = false;
    unsigned generation = 0;
};
static void Status(std::shared_ptr<View> const& view, const wchar_t* message) {
    if (auto root = view->root.get()) {
        auto label = root.FindName(L"Status").as<TextBlock>();
        label.Text(message);
        label.Visibility(*message ? Visibility::Visible : Visibility::Collapsed);
    }
}
static fire_and_forget Refresh(std::shared_ptr<View> view);
struct PinState { GUID id{}; bool pinned = false, allowed = false; };

static fire_and_forget TogglePin(std::shared_ptr<View> view, PinState pin) {
    try {
        Windows::Foundation::IInspectable operation{nullptr};
        check_hresult(pin.pinned ? view->shell->Unpin(pin.id,put_abi(operation))
                                 : view->shell->Pin(pin.id,put_abi(operation)));
        co_await operation.as<IAsyncAction>();
        Refresh(view);
    } catch (...) { Status(view,L"Could not change this pin."); }
}

static fire_and_forget LoadPreview(Grid card, DataPackageView content) {
    try {
        auto text = card.FindName(L"Preview").as<TextBlock>();
        if (content.Contains(StandardDataFormats::Bitmap())) {
            auto bitmap = co_await content.GetBitmapAsync();
            auto stream = co_await bitmap.OpenReadAsync();
            Media::Imaging::BitmapImage source;
            source.DecodePixelHeight(136);
            co_await source.SetSourceAsync(stream);
            card.FindName(L"Thumbnail").as<Image>().Source(source);
            text.Visibility(Visibility::Collapsed);
            Automation::AutomationProperties::SetName(card.FindName(L"Select").as<Button>(),L"Clipboard image");
        } else if (content.Contains(StandardDataFormats::Text())) {
            auto value = co_await content.GetTextAsync();
            size_t length = (std::min<size_t>)(value.size(),512);
            if (length < value.size() && IS_HIGH_SURROGATE(value[length-1])) --length;
            // A truncated view has no trailing NUL for a borrowed WinRT string.
            text.Text(length == value.size() ? value : hstring(value.c_str(), static_cast<uint32_t>(length)));
        }
    } catch (...) {}
}

static Grid MakeListCard(bool allowed, bool pinned) {
    auto card = Markup::XamlReader::Load(cardMarkup).as<Grid>();
    auto face = card.FindName(L"Face").as<Grid>();
    auto remove = card.FindName(L"Delete").as<Button>();
    auto more = card.FindName(L"More").as<Button>();
    auto button = card.FindName(L"Pin").as<Button>();
    auto outline = card.FindName(L"HoverOutline").as<Border>();
    card.PointerEntered([outline](auto&&,auto&&){ outline.Opacity(1); });
    card.PointerExited([outline](auto&&,auto&&){ outline.Opacity(0); });
    if (allowed || pinned) {
        button.Visibility(Visibility::Visible);
        button.IsEnabled(allowed);
        if (pinned) {
            button.Content(Markup::XamlReader::Load(LR"X(<Path xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Width="14" Height="14" Stretch="Uniform" Fill="{ThemeResource SystemControlForegroundBaseHighBrush}" Data="M 8,1 L 15,8 L 13,9 L 12,8 L 9,11 L 9,13 L 8,14 L 5,11 L 1,15 L 0,15 L 4,10 L 2,8 L 3,7 L 5,7 L 8,4 L 7,3 Z"/>)X"));
        } else {
            button.Content(box_value(hstring(L"\xE718")));
        }
        auto name = pinned ? L"Unpin" : L"Pin";
        Automation::AutomationProperties::SetName(button,name);
        ToolTipService::SetToolTip(button,box_value(hstring(name)));
    }
    auto transform = face.RenderTransform().as<Media::TranslateTransform>();
    more.Click([remove,transform](auto&&,auto&&){
        using namespace Media::Animation;
        bool open = remove.Visibility() == Visibility::Collapsed;
        remove.Visibility(open ? Visibility::Visible : Visibility::Collapsed);
        DoubleAnimation slide;
        slide.To(open ? -58.0 : 0.0);
        Duration duration{};
        duration.Type = DurationType::TimeSpan;
        duration.TimeSpan = std::chrono::milliseconds(160);
        slide.Duration(duration);
        CubicEase ease; ease.EasingMode(EasingMode::EaseOut); slide.EasingFunction(ease);
        Storyboard::SetTarget(slide,transform);
        Storyboard::SetTargetProperty(slide,L"X");
        Storyboard story; story.Children().Append(slide); story.Begin();
    });
    return card;
}

static Grid MakeCard(std::shared_ptr<View> const& view, ClipboardHistoryItem const& item, PinState pin) {
    auto card = MakeListCard(pin.allowed,pin.pinned);
    card.FindName(L"Pin").as<Button>().Click([view,pin](auto&&,auto&&){ TogglePin(view,pin); });
    auto remove = card.FindName(L"Delete").as<Button>();
    remove.Click([view,item](auto&&,auto&&){
        try { if (Clipboard::DeleteItemFromHistory(item)) { Refresh(view); return; } } catch (...) {}
        Status(view,L"Could not delete this clip.");
    });
    card.FindName(L"Select").as<Button>().Click([view,item](auto&&,auto&&){
        try { if (Clipboard::SetHistoryItemAsContent(item)==SetHistoryItemAsContentStatus::Success) return; } catch (...) {}
        Status(view,L"Could not select this clip.");
    });
    LoadPreview(card,item.Content());
    return card;
}

static fire_and_forget Refresh(std::shared_ptr<View> view) {
    if (view->busy) co_return;
    view->busy = true;
    auto generation = view->generation;
    try {
        auto history = co_await Clipboard::GetHistoryItemsAsync();
        std::map<std::wstring,PinState> pins;
        if (view->shell && history.Status()==ClipboardHistoryItemsResultStatus::Success) try {
            IAsyncOperation<ShellItems> operation{nullptr};
            check_hresult(view->shell->Items(put_abi(operation)));
            auto items = co_await operation;
            for (auto const& item : items) {
                auto abi = static_cast<ShellItemAbi*>(get_abi(item));
                PinState pin;
                check_hresult(abi->Id(&pin.id));
                check_hresult(abi->IsPinned(&pin.pinned));
                check_hresult(abi->CanPinUnpin(&pin.allowed));
                wchar_t key[40]; StringFromGUID2(pin.id,key,40);
                pins.emplace(key,pin);
            }
        } catch (...) {}
        auto root = view->root.get();
        if (generation == view->generation && root && root.IsLoaded()) {
            auto viewport = root.FindName(L"HistoryViewport").as<Grid>();
            auto rows = root.FindName(L"Cards").as<StackPanel>().Children();
            std::map<hstring,float> previousY;
            for (auto const& row : rows) {
                auto card = row.as<Grid>();
                previousY.emplace(unbox_value<hstring>(card.Tag()),
                    card.TransformToVisual(viewport).TransformPoint({0,0}).Y);
            }
            bool changed = false;
            unsigned index = 0;
            if (history.Status()==ClipboardHistoryItemsResultStatus::Success) for (auto const& item : history.Items()) {
                auto id = item.Id();
                std::wstring normalized(id);
                if (!normalized.empty() && normalized.front()!=L'{') normalized = L"{" + normalized + L"}";
                GUID guid{}; PinState pin;
                if (SUCCEEDED(CLSIDFromString(normalized.c_str(),&guid))) {
                    wchar_t key[40]; StringFromGUID2(guid,key,40);
                    if (auto it=pins.find(key); it!=pins.end()) pin=it->second;
                }
                auto tag = std::wstring(id) + (pin.pinned ? L"/p" : L"/u") + (pin.allowed ? L"+" : L"-");
                // Keep unchanged controls to preserve focus and an open action menu.
                unsigned found=index;
                for (;found<rows.Size();++found)
                    if (unbox_value<hstring>(rows.GetAt(found).as<Grid>().Tag())==tag) break;
                if (found!=index || found==rows.Size()) {
                    Grid card{nullptr};
                    if (found<rows.Size()) { card=rows.GetAt(found).as<Grid>(); rows.RemoveAt(found); }
                    else { card=MakeCard(view,item,pin); card.Tag(box_value(hstring(tag))); }
                    rows.InsertAt(index,card);
                    changed = true;
                }
                ++index;
            }
            changed = changed || rows.Size()>index;
            while (rows.Size()>index) rows.RemoveAtEnd();
            if (changed && index && !previousY.empty()) {
                using namespace Media::Animation;
                viewport.UpdateLayout();
                Storyboard movement;
                for (auto const& row : rows) {
                    auto card = row.as<Grid>();
                    auto old = previousY.find(unbox_value<hstring>(card.Tag()));
                    if (old == previousY.end()) continue;
                    auto transform = card.RenderTransform().try_as<Media::TranslateTransform>();
                    double y = card.TransformToVisual(viewport).TransformPoint({0,0}).Y;
                    double delta = old->second - y;
                    if (std::abs(delta)<0.5) continue;
                    if (transform) delta += transform.Y();
                    else { transform = Media::TranslateTransform(); card.RenderTransform(transform); }
                    double height = viewport.ActualHeight();
                    DoubleAnimation slide;
                    slide.From(std::clamp(delta,-height,height)); slide.To(0.0);
                    Duration duration{}; duration.Type = DurationType::TimeSpan;
                    duration.TimeSpan = std::chrono::milliseconds(250); slide.Duration(duration);
                    CubicEase ease; ease.EasingMode(EasingMode::EaseOut); slide.EasingFunction(ease);
                    Storyboard::SetTarget(slide,transform); Storyboard::SetTargetProperty(slide,L"Y");
                    movement.Children().Append(slide);
                }
                if (movement.Children().Size()) movement.Begin();
            }
            root.FindName(L"Clear").as<Button>().IsEnabled(index!=0);
            Status(view,index ? L"" : history.Status()==ClipboardHistoryItemsResultStatus::Success ? L"Clipboard history is empty." :
                history.Status()==ClipboardHistoryItemsResultStatus::ClipboardHistoryDisabled ? L"Turn on clipboard history in Windows settings." : L"Clipboard history is unavailable.");
        }
    } catch (...) {
        if (generation == view->generation) Status(view,L"Clipboard history is unavailable.");
    }
    view->busy=false;
}

static void Wire(FrameworkElement const& root) {
    auto view=std::make_shared<View>();
    view->root=make_weak(root);
    view->shell=OpenShell();
    auto viewport = root.FindName(L"HistoryViewport").as<Grid>();
    auto visual = Hosting::ElementCompositionPreview::GetElementVisual(viewport);
    visual.Clip(visual.Compositor().CreateInsetClip());
    root.FindName(L"Clear").as<Button>().Click([view](auto&&,auto&&){
        try { if (Clipboard::ClearHistory()) { Refresh(view); return; } } catch (...) {}
        Status(view,L"Could not clear clipboard history.");
    });
    DispatcherTimer timer;
    timer.Interval(std::chrono::seconds(2));
    timer.Tick([view](auto&&,auto&&){ Refresh(view); });
    root.Loaded([view,timer](auto&&,auto&&){ Refresh(view); timer.Start(); });
    root.Unloaded([view,timer](auto const& sender,auto&&){
        timer.Stop(); ++view->generation;
        sender.template as<FrameworkElement>().FindName(L"Cards").template as<StackPanel>().Children().Clear();
    });
    if (root.IsLoaded()) { Refresh(view); timer.Start(); }
}
} // namespace clipboardhistory

namespace notes {
using namespace Windows::Data::Json;

static std::wstring Build() {
    std::wstring markup = LR"X(<Border Background="#20888888" CornerRadius="8" Padding="8"><Grid>
<Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition Height="*"/><RowDefinition Height="Auto"/></Grid.RowDefinitions>
<TextBlock Text="Notes" VerticalAlignment="Center" Margin="2,0"/>
<StackPanel Orientation="Horizontal" HorizontalAlignment="Right">)X";
    auto action = [&](const wchar_t* name, const wchar_t* glyph, const wchar_t* label, bool visible) {
        markup += std::wstring(L"<Button Name='") + name + L"' Content='" + glyph +
            L"' AutomationProperties.Name='" + label + L"' ToolTipService.ToolTip='" + label +
            L"' Visibility='" + (visible ? L"Visible" : L"Collapsed") +
            L"' Width='24' Height='24' MinWidth='0' MinHeight='0' Padding='0' CornerRadius='4' BorderThickness='0' Background='Transparent' FontFamily='Segoe Fluent Icons' FontSize='12'/>";
    };
    action(L"Add", L"&#xE710;", L"Add note", true);
    action(L"Save", L"&#xE73E;", L"Save note", false);
    action(L"Discard", L"&#xE733;", L"Discard changes", false);
    return markup + LR"X(</StackPanel>
<Grid Name="List" Grid.Row="1" Margin="0,4,0,0"><ScrollViewer HorizontalScrollBarVisibility="Disabled" VerticalScrollBarVisibility="Auto"><StackPanel Name="Cards" Spacing="6"><StackPanel.ChildrenTransitions><TransitionCollection><RepositionThemeTransition/></TransitionCollection></StackPanel.ChildrenTransitions></StackPanel></ScrollViewer>
<TextBlock Name="Empty" Text="No notes yet" FontSize="12" Opacity="0.7" IsHitTestVisible="False"/></Grid>
<TextBox Name="Editor" Grid.Row="1" Margin="0,4,0,0" AcceptsReturn="True" TextWrapping="Wrap" PlaceholderText="Write a note" VerticalContentAlignment="Top" Visibility="Collapsed"/>
<TextBlock Grid.Row="2" Name="Error" FontSize="12" TextWrapping="Wrap" Visibility="Collapsed"/></Grid></Border>)X";
}

struct Note { hstring text; bool pinned; };
struct View {
    weak_ref<FrameworkElement> root;
    std::vector<Note> notes;
    size_t editing = 0;
};

static void Edit(std::shared_ptr<View> const& view, size_t index, bool open) {
    auto root = view->root.get();
    if (!root) return;
    for (auto name : {L"Save", L"Discard", L"Editor"})
        root.FindName(name).as<UIElement>().Visibility(open ? Visibility::Visible : Visibility::Collapsed);
    for (auto name : {L"Add", L"List"})
        root.FindName(name).as<UIElement>().Visibility(open ? Visibility::Collapsed : Visibility::Visible);
    root.FindName(L"Error").as<TextBlock>().Visibility(Visibility::Collapsed);
    auto editor = root.FindName(L"Editor").as<TextBox>();
    view->editing = index;
    editor.Text(open && index < view->notes.size() ? view->notes[index].text : hstring());
    if (open) editor.Focus(FocusState::Programmatic);
}

static constexpr size_t capacity = 131072;
static bool Store(std::shared_ptr<View> const& view, std::vector<Note> next) {
    JsonArray entries;
    for (auto const& note : next) {
        JsonObject obj;
        obj.Insert(L"text", JsonValue::CreateStringValue(note.text));
        obj.Insert(L"pinned", JsonValue::CreateBooleanValue(note.pinned));
        entries.Append(obj);
    }
    auto data = entries.Stringify();
    if (data.size() < capacity && Wh_SetStringValue(L"notesV1", data.c_str())) {
        view->notes = std::move(next);
        return true;
    }
    if (auto root = view->root.get()) {
        auto label = root.FindName(L"Error").as<TextBlock>();
        label.Text(data.size() >= capacity ? L"Notes storage is full." : L"Could not save this change.");
        label.Visibility(Visibility::Visible);
    }
    return false;
}

static void Render(std::shared_ptr<View> const& view) {
    auto root = view->root.get();
    if (!root) return;
    auto rows = root.FindName(L"Cards").as<StackPanel>().Children();
    rows.Clear();
    root.FindName(L"Empty").as<TextBlock>().Visibility(view->notes.empty() ? Visibility::Visible : Visibility::Collapsed);
    for (size_t i = 0; i < view->notes.size(); ++i) {
        auto card = clipboardhistory::MakeListCard(true,view->notes[i].pinned);
        auto weakCard = make_weak(card);
        auto indexOfCard = [weakCard]() {
            auto row = weakCard.get();
            uint32_t index;
            if (row) {
                auto panel = row.Parent().try_as<StackPanel>();
                if (panel && panel.Children().IndexOf(row,index)) return index;
            }
            return UINT32_MAX;
        };
        card.FindName(L"Preview").as<TextBlock>().Text(view->notes[i].text);
        card.FindName(L"Select").as<Button>().Click([view,indexOfCard](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){
            auto index = indexOfCard();
            if (index < view->notes.size()) Edit(view,index,true);
        });
        card.FindName(L"Pin").as<Button>().Click([view,indexOfCard](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){
            auto index = indexOfCard();
            if (index >= view->notes.size()) return;
            auto next = view->notes;
            next[index].pinned = !next[index].pinned;
            std::stable_partition(next.begin(),next.end(),[](auto const& n){ return n.pinned; });
            if (Store(view,std::move(next))) Render(view);
        });
        card.FindName(L"Delete").as<Button>().Click([view,indexOfCard](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){
            auto index = indexOfCard();
            auto root = view->root.get();
            if (!root || index >= view->notes.size()) return;
            auto next = view->notes;
            next.erase(next.begin()+index);
            if (Store(view,std::move(next))) {
                root.FindName(L"Cards").as<StackPanel>().Children().RemoveAt(index);
                if (view->notes.empty()) root.FindName(L"Empty").as<TextBlock>().Visibility(Visibility::Visible);
            }
        });
        rows.Append(card);
    }
}

static void Wire(FrameworkElement const& root) {
    auto view = std::make_shared<View>();
    view->root = make_weak(root);
    std::vector<wchar_t> buffer(capacity);
    if (Wh_GetStringValue(L"notesV1",buffer.data(),buffer.size())) {
        for (auto entry : JsonArray::Parse(buffer.data())) {
            auto obj = entry.GetObject();
            view->notes.push_back({obj.GetNamedString(L"text"),obj.GetNamedBoolean(L"pinned")});
        }
    }
    root.FindName(L"Add").as<Button>().Click([view](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){ Edit(view,view->notes.size(),true); });
    root.FindName(L"Discard").as<Button>().Click([view](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){ Edit(view,0,false); });
    root.FindName(L"Save").as<Button>().Click([view](Windows::Foundation::IInspectable const&, RoutedEventArgs const&){
        auto root = view->root.get();
        if (!root) return;
        auto text = root.FindName(L"Editor").as<TextBox>().Text();
        if (std::wstring_view(text).find_first_not_of(L" \t\r\n") == std::wstring_view::npos) return;
        auto next = view->notes;
        if (view->editing < next.size()) next[view->editing].text = text;
        else next.insert(std::find_if(next.begin(),next.end(),[](auto const& n){ return !n.pinned; }),{text,false});
        if (Store(view,std::move(next))) { Edit(view,0,false); Render(view); }
    });
    Render(view);
}
} // namespace notes

namespace wallpaper {
namespace fs = std::filesystem;
using namespace Windows::Storage;
using namespace Windows::Storage::Streams;

struct Item {
    std::wstring file, thumbnail;
};
struct View {
    weak_ref<FrameworkElement> root;
    std::vector<Item> items;
    std::wstring seed, folder;
    int index = -1, page = 0, lastPage = 1, version = -1;
    bool local = false, busy = false, ready = false;
};
static std::atomic<int> settingsVersion{0};

static std::wstring Build() {
    return LR"(<Grid CornerRadius="8" Background="#30888888">
<Image Name="Photo" Stretch="UniformToFill" AutomationProperties.Name="Wallpaper preview"/>
<StackPanel Name="Problem" Visibility="Collapsed" HorizontalAlignment="Center" VerticalAlignment="Center" Spacing="3">
<FontIcon Glyph="&#xE783;" FontSize="20"/><TextBlock Text="Something went wrong" FontSize="12"/></StackPanel>
<StackPanel Orientation="Horizontal" HorizontalAlignment="Right" VerticalAlignment="Top" Margin="8" Spacing="4">
<Button Name="ChooseFolder" Visibility="Collapsed" AutomationProperties.Name="Choose wallpaper folder" ToolTipService.ToolTip="Choose wallpaper folder" Width="28" Height="28" MinWidth="0" MinHeight="0" Padding="0" BorderThickness="0" CornerRadius="4"><FontIcon Glyph="&#xE70F;" FontSize="14"/></Button>
<Button Name="SwitchSource" Width="28" Height="28" MinWidth="0" MinHeight="0" Padding="0" BorderThickness="0" CornerRadius="4"><FontIcon Name="SourceIcon" Glyph="&#xE753;" FontSize="15"/></Button>
</StackPanel>
<Button Name="Previous" AutomationProperties.Name="Previous" ToolTipService.ToolTip="Previous" HorizontalAlignment="Left" VerticalAlignment="Center" Margin="4,0" Padding="0" MinWidth="0" Width="20" Height="44" BorderThickness="0" CornerRadius="4"><FontIcon Glyph="&#xE76B;" FontSize="12"/></Button>
<Button Name="Next" AutomationProperties.Name="Next" ToolTipService.ToolTip="Next" HorizontalAlignment="Right" VerticalAlignment="Center" Margin="4,0" Padding="0" MinWidth="0" Width="20" Height="44" BorderThickness="0" CornerRadius="4"><FontIcon Glyph="&#xE76C;" FontSize="12"/></Button>
<Button Name="Action" IsEnabled="False" HorizontalAlignment="Stretch" VerticalAlignment="Bottom" Margin="10" Padding="0" MinHeight="0" Height="28" CornerRadius="4" BorderThickness="0"><StackPanel Orientation="Horizontal" Spacing="6"><FontIcon Name="Mark" Glyph="&#xE73E;" FontSize="13"/><TextBlock Name="Caption" Text="Apply" FontSize="12"/></StackPanel></Button>
</Grid>)";
}

static void LoadPage(View& v) {
    if (v.local) {
        if (v.folder.empty()) throw hresult_error(E_INVALIDARG);
        for (const auto& entry : fs::directory_iterator(v.folder)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().wstring();
            if (!_wcsicmp(ext.c_str(), L".jpg") || !_wcsicmp(ext.c_str(), L".jpeg") ||
                !_wcsicmp(ext.c_str(), L".png") || !_wcsicmp(ext.c_str(), L".bmp"))
                v.items.push_back({entry.path().wstring(), {}});
        }
        std::sort(v.items.begin(), v.items.end(), [](auto& a, auto& b){ return a.file < b.file; });
        v.page = v.lastPage = 1;
        return;
    }
    std::wstring url = L"https://wallhaven.cc/api/v1/search?purity=100&sorting=random&page=" + std::to_wstring(v.page+1);
    if (!v.seed.empty()) url += L"&seed=" + v.seed;
    auto result = weatherw::GetJson(url);
    auto meta = result.GetNamedObject(L"meta");
    for (auto value : result.GetNamedArray(L"data")) {
        auto entry = value.GetObject();
        if (entry.GetNamedString(L"purity", L"") != L"sfw") continue;
        std::wstring file(entry.GetNamedString(L"path")), thumb(entry.GetNamedObject(L"thumbs").GetNamedString(L"large"));
        if (file.starts_with(L"https://w.wallhaven.cc/") && thumb.starts_with(L"https://th.wallhaven.cc/"))
            v.items.push_back({file, thumb});
    }
    v.seed = meta.GetNamedString(L"seed", L"");
    v.lastPage = static_cast<int>(meta.GetNamedNumber(L"last_page"));
    ++v.page;
}

struct Desktop {
    std::vector<std::pair<std::wstring,std::wstring>> monitors;
    com_ptr<IShellItemArray> slideshow;
    DESKTOP_SLIDESHOW_OPTIONS options{};
    UINT interval{};
};
static std::mutex desktopLock;
static Desktop previous;
static Item applied;
static Desktop Capture(IDesktopWallpaper* desktop) {
    Desktop state;
    DESKTOP_SLIDESHOW_STATE status{};
    check_hresult(desktop->GetStatus(&status));
    if (status & DSS_SLIDESHOW) {
        check_hresult(desktop->GetSlideshow(state.slideshow.put()));
        check_hresult(desktop->GetSlideshowOptions(&state.options, &state.interval));
    }
    UINT count{};
    check_hresult(desktop->GetMonitorDevicePathCount(&count));
    for (UINT i = 0; i < count; ++i) {
        wchar_t *id = nullptr, *path = nullptr;
        check_hresult(desktop->GetMonitorDevicePathAt(i, &id));
        auto hr = desktop->GetWallpaper(id, &path);
        if (SUCCEEDED(hr)) state.monitors.emplace_back(id, path ? path : L"");
        CoTaskMemFree(id);
        CoTaskMemFree(path);
        check_hresult(hr);
    }
    if (state.monitors.empty()) throw hresult_error(E_FAIL);
    return state;
}
static void ChangeDesktop(Item const& item, bool local, bool undo) {
    std::lock_guard lock(desktopLock);
    auto desktop = create_instance<IDesktopWallpaper>(CLSID_DesktopWallpaper, CLSCTX_ALL);
    if (undo) {
        if (applied.file != item.file) throw hresult_error(E_FAIL);
        if (previous.slideshow) {
            check_hresult(desktop->SetSlideshow(previous.slideshow.get()));
            check_hresult(desktop->SetSlideshowOptions(previous.options, previous.interval));
        } else {
            for (auto& [monitor, path] : previous.monitors)
                check_hresult(desktop->SetWallpaper(monitor.c_str(), path.c_str()));
        }
        applied = {};
        previous = {};
        return;
    }
    auto snapshot = Capture(desktop.get());
    fs::path path(item.file);
    if (!local) {
        wchar_t* appData = nullptr;
        check_hresult(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &appData));
        auto directory = fs::path(appData) / L"StartMenuWidgets" / L"Wallpaper";
        CoTaskMemFree(appData);
        fs::create_directories(directory);
        // Keep only the slots needed for the active desktop and one-step undo.
        unsigned slot = 0;
        do {
            path = directory / (L"wallpaper-" + std::to_wstring(slot++) + fs::path(item.file).extension().wstring());
        } while (std::any_of(snapshot.monitors.begin(), snapshot.monitors.end(), [&](auto& m){return !_wcsicmp(m.second.c_str(),path.c_str());}) ||
                 std::any_of(previous.monitors.begin(), previous.monitors.end(), [&](auto& m){return !_wcsicmp(m.second.c_str(),path.c_str());}));
        auto bytes = weatherw::HttpGetBytes(item.file, 128u*1024*1024);
        std::ofstream out;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(path, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), bytes.size());
        out.close();
    }
    check_hresult(desktop->SetWallpaper(nullptr, path.c_str()));
    previous = std::move(snapshot);
    applied = item;
}

static Item AppliedItem() {
    // Navigation never waits for a full-resolution download on the UI thread.
    std::unique_lock lock(desktopLock, std::try_to_lock);
    return lock.owns_lock() ? applied : Item{};
}

static std::thread pickerThread;
static std::atomic<bool> stopPicker{false};
static std::atomic<DWORD> pickerThreadId{0};

static std::wstring LocalFolder() {
    std::vector<wchar_t> saved(32768);
    if (!Wh_GetStringValue(L"wallpaperPickedFolder", saved.data(), saved.size())) return {};
    return saved.data();
}

static bool ChooseFolder(std::wstring current) {
    auto dialog = create_instance<IFileOpenDialog>(CLSID_FileOpenDialog, CLSCTX_INPROC_SERVER);
    FILEOPENDIALOGOPTIONS options{};
    check_hresult(dialog->GetOptions(&options));
    check_hresult(dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST));
    dialog->SetTitle(L"Choose wallpaper folder");
    com_ptr<IShellItem> initial;
    if (!current.empty() && SUCCEEDED(SHCreateItemFromParsingName(
            current.c_str(), nullptr, IID_PPV_ARGS(initial.put())))) {
        dialog->SetFolder(initial.get());
    }
    auto result = dialog->Show(nullptr);
    if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return false;
    check_hresult(result);
    com_ptr<IShellItem> folder;
    check_hresult(dialog->GetResult(folder.put()));
    PWSTR path = nullptr;
    check_hresult(folder->GetDisplayName(SIGDN_FILESYSPATH, &path));
    bool saved = Wh_SetStringValue(L"wallpaperPickedFolder", path);
    CoTaskMemFree(path);
    if (!saved) throw hresult_error(E_FAIL);
    return true;
}

// The two hosts share Windhawk mod storage. Only Explorer owns the shell dialog.
static void PickerWorker() {
    auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) return;
    pickerThreadId = GetCurrentThreadId();
    while (!stopPicker) {
        DWORD shellPid = 0;
        GetWindowThreadProcessId(GetShellWindow(), &shellPid);
        if (shellPid && shellPid != GetCurrentProcessId()) break;
        int request = Wh_GetIntValue(L"wallpaperPickerRequest", 0);
        if (request && Wh_SetIntValue(L"wallpaperPickerRequest", 0) &&
            GetTickCount() - static_cast<DWORD>(request) < 5000) {
            try {
                if (ChooseFolder(LocalFolder()))
                    Wh_SetIntValue(L"wallpaperPickerResult", request);
            } catch (...) {
                Wh_Log(L"Wallpaper folder picker failed: %08X", static_cast<unsigned>(to_hresult().value));
                Wh_SetIntValue(L"wallpaperPickerResult", 0);
            }
        }
        Sleep(200);
    }
    pickerThreadId = 0;
    CoUninitialize();
}

static void StopPicker() {
    stopPicker = true;
    while (pickerThreadId.load()) {
        EnumThreadWindows(pickerThreadId.load(), [](HWND window, LPARAM) -> BOOL {
            wchar_t name[32]{};
            GetClassNameW(window,name,ARRAYSIZE(name));
            if (wcscmp(name,L"#32770") == 0) PostMessageW(window,WM_CLOSE,0,0);
            return TRUE;
        }, 0);
        Sleep(50);
    }
    if (pickerThread.joinable()) pickerThread.join();
}

static void OpenFolderPicker() {
    DWORD explorer = 0;
    GetWindowThreadProcessId(GetShellWindow(), &explorer);
    if (explorer) AllowSetForegroundWindow(explorer);
    Wh_SetIntValue(L"wallpaperPickerRequest", static_cast<int>(GetTickCount()));
}

static fire_and_forget Update(std::shared_ptr<View> v, int direction, bool action = false) {
    auto root = v->root.get();
    if (!root || v->busy) co_return;
    v->busy = true;
    auto photo = Get<Image>(root,L"Photo");
    auto button = Get<Button>(root,L"Action");
    auto problem = Get<UIElement>(root,L"Problem");
    apartment_context ui;
    bool failed = false;
    try {
        auto version = settingsVersion.load();
        if (version != v->version) {
            v->local = Wh_GetIntValue(L"wallpaperLocal", 0) != 0;
            auto source = Get<Button>(root,L"SwitchSource");
            auto hint = v->local ? L"Local – switch to online" : L"Online – switch to local";
            ToolTipService::SetToolTip(source, box_value(hstring(hint)));
            Automation::AutomationProperties::SetName(source, hint);
            Get<FontIcon>(root,L"SourceIcon").Glyph(v->local ? L"\uE74E" : L"\uE753");
            Show(Get<Button>(root,L"ChooseFolder"), v->local);
            photo.Source(nullptr);
            v->ready = false;
            v->folder = LocalFolder();
            v->items.clear(); v->index = -1; v->page = 0; v->lastPage = 1; v->seed.clear();
            auto last = AppliedItem();
            if (!v->local && !last.thumbnail.empty()) v->items.push_back(last);
            v->version = version; direction = 1; action = false;
        }
        button.IsEnabled(false);
        Show(problem,false);
        if (action && v->ready) {
            Item item = v->items.at(v->index);
            bool undo = AppliedItem().file == item.file;
            co_await resume_background();
            ChangeDesktop(item, v->local, undo);
        } else {
            v->ready = false;
            double width = root.ActualWidth(), height = root.ActualHeight();
            if (width <= 0) width = Grid::GetColumnSpan(root) * kTile;
            if (height <= 0) height = Grid::GetRowSpan(root) * kTile;
            double scale = root.XamlRoot() ? root.XamlRoot().RasterizationScale() : 1.0;
            co_await resume_background();
            bool firstLocal = v->local && !v->page;
            int target = v->index < 0 ? 0 : v->index + direction;
            if (target >= static_cast<int>(v->items.size()) && v->page < v->lastPage) LoadPage(*v);
            if (firstLocal) {
                auto last = AppliedItem();
                auto it = std::find_if(v->items.begin(),v->items.end(),[&](auto& i){return i.file == last.file;});
                if (it != v->items.end()) target = static_cast<int>(it-v->items.begin());
            }
            if (v->items.empty()) {
                v->page = 0;
                throw hresult_error(E_FAIL);
            }
            if (target >= static_cast<int>(v->items.size())) target = 0;
            if (target < 0) target = static_cast<int>(v->items.size())-1;
            v->index = target;
            Item item = v->items[target];
            IRandomAccessStream stream{nullptr};
            if (v->local) {
                auto file = co_await StorageFile::GetFileFromPathAsync(item.file);
                stream = co_await file.OpenAsync(FileAccessMode::Read);
            } else {
                auto bytes = weatherw::HttpGetBytes(item.thumbnail, 8*1024*1024);
                InMemoryRandomAccessStream memory;
                DataWriter writer(memory);
                writer.WriteBytes(array_view<const uint8_t>(reinterpret_cast<const uint8_t*>(bytes.data()),
                    reinterpret_cast<const uint8_t*>(bytes.data()+bytes.size())));
                co_await writer.StoreAsync();
                writer.DetachStream();
                memory.Seek(0);
                stream = memory;
            }
            auto decoder = co_await Windows::Graphics::Imaging::BitmapDecoder::CreateAsync(stream);
            double w = decoder.OrientedPixelWidth(), h = decoder.OrientedPixelHeight();
            double factor = (std::min)(1.0,(std::max)((std::max)(width,1.0)*scale/w,(std::max)(height,1.0)*scale/h));
            stream.Seek(0);
            co_await ui;
            Media::Imaging::BitmapImage bitmap;
            bitmap.DecodePixelWidth((std::max)(1,static_cast<int>(std::ceil(w*factor))));
            co_await bitmap.SetSourceAsync(stream);
            photo.Source(bitmap);
            v->ready = true;
        }
    } catch (...) { failed = true; }
    co_await ui;
    if (failed && !v->ready) photo.Source(nullptr);
    Show(problem,failed);
    bool undo = v->ready && AppliedItem().file == v->items[v->index].file;
    Get<TextBlock>(root,L"Caption").Text(undo ? L"Undo" : L"Apply");
    Get<FontIcon>(root,L"Mark").Glyph(undo ? L"\uE7A7" : L"\uE73E");
    button.IsEnabled(v->ready);
    v->busy = false;
}

static void StyleWallpaperButton(FrameworkElement const& element) {
    auto button = element.as<Button>();
    const bool light = button.ActualTheme() == ElementTheme::Light;
    const uint8_t tone = light ? 246 : 38;
    auto brush = [tone](uint8_t alpha) {
        return Media::SolidColorBrush(Windows::UI::Color{alpha,tone,tone,tone});
    };
    button.Background(brush(166));
    button.Resources().Insert(box_value(L"ButtonBackgroundPointerOver"), brush(224));
    button.Resources().Insert(box_value(L"ButtonBackgroundPressed"), brush(250));
    auto foreground = Media::SolidColorBrush(light ? Windows::UI::Colors::Black() : Windows::UI::Colors::White());
    button.Foreground(foreground);
    button.Resources().Insert(box_value(L"ButtonForegroundPointerOver"), foreground);
    button.Resources().Insert(box_value(L"ButtonForegroundPressed"), foreground);
}

static void Wire(FrameworkElement const& root) {
    auto v = std::make_shared<View>();
    v->root = make_weak(root);
    for (auto name : {L"Previous", L"Next", L"Action", L"SwitchSource", L"ChooseFolder"}) {
        auto button = Get<Button>(root,name);
        StyleWallpaperButton(button);
        button.ActualThemeChanged([](FrameworkElement const& sender, auto&&){ StyleWallpaperButton(sender); });
    }
    Get<Button>(root,L"SwitchSource").Click([v](auto&&,auto&&) {
        if (Wh_SetIntValue(L"wallpaperLocal", !Wh_GetIntValue(L"wallpaperLocal", 0))) {
            ++settingsVersion;
            Update(v,1);
        }
    });
    Get<Button>(root,L"ChooseFolder").Click([](auto&&,auto&&) {
        OpenFolderPicker();
    });
    Get<Button>(root,L"Previous").Click([v](auto&&,auto&&){Update(v,-1);});
    Get<Button>(root,L"Next").Click([v](auto&&,auto&&){Update(v,1);});
    Get<Button>(root,L"Action").Click([v](auto&&,auto&&){Update(v,0,true);});
    DispatcherTimer timer;
    timer.Interval(std::chrono::seconds(1));
    timer.Tick([v, result = Wh_GetIntValue(L"wallpaperPickerResult",0)](auto&&,auto&&) mutable {
        if (v->busy) return;
        if (v->local) {
            int latest = Wh_GetIntValue(L"wallpaperPickerResult",0);
            if (latest != result) {
                result = latest;
                v->version = -1;
            }
        }
        if (v->version != settingsVersion.load()) Update(v,1);
    });
    root.Loaded([v,timer](auto&&,auto&&){timer.Start(); if (!v->ready) Update(v,1);});
    root.Unloaded([timer](auto&&,auto&&){timer.Stop();});
    if (root.IsLoaded()) {timer.Start(); Update(v,1);}
}
} // namespace wallpaper

struct Widget {
    const wchar_t* name;
    int row, col, height, width;
    std::wstring (*build)();
    void (*wire)(FrameworkElement const&) = nullptr;
};
static const Widget kWidgets[] = {
    {L"Profile",0,0,1,1,ProfileWidget,WireProfile}, {L"Music",0,1,1,2,MusicWidget,mediaw::Wire},
    {L"Weather",0,3,1,1,WeatherWidget,weatherw::Wire}, {L"Network",1,0,1,1,NetWidget,sysstats::WireNet},
    {L"RAM",1,1,1,1,RamWidget,sysstats::WireRam}, {L"Clock",1,2,1,1,ClockWidget},
    {L"Stopwatch",1,3,1,1,StopwatchWidget,WireStopwatch}, {L"CPU",2,0,1,1,CpuWidget,sysstats::WireCpu},
    {L"GPU",2,1,1,1,GpuWidget,sysstats::WireGpu}, {L"Timer",2,2,1,1,TimerWidget,WireTimer},
    {L"Quick launch",2,3,1,1,QuickLaunchWidget,WireQuickLaunch},
    {L"Notes",-1,0,1,1,notes::Build,notes::Wire},
    {L"Clipboard history",-1,0,1,1,clipboardhistory::Build,clipboardhistory::Wire},
    {L"Quick Toggle",-1,0,1,1,quicktoggle::Build,quicktoggle::Wire},
    {L"Wallpaper",-1,0,1,1,wallpaper::Build,wallpaper::Wire},
    {L"Lyrics",-1,0,1,2,lyrics::Build,lyrics::Wire}
};

struct Placement {
    std::wstring id, title;
    int row, col, height, width;
    bool AllowedSize() const {
        if (id.starts_with(L"custom/")) return width>=1 && width<=2 && height>=1 && height<=2;
        return (width==2 && height>=1 && height<=3) || (width==3 && height==2);
    }
};
struct Layout {
    bool showLabels = true;
    int rows = kRows, cols = kCols;
    std::vector<Placement> tiles;
    bool Fits(const Placement& p, int skip = -1, int other = -1) const {
        if (p.row < 0 || p.col < 0 || p.height < 1 || p.width < 1 ||
            p.height > rows || p.width > cols || p.row > rows-p.height || p.col > cols-p.width) return false;
        for (int i = 0; i < (int)tiles.size(); ++i) {
            const auto& q = tiles[i];
            if (i != skip && i != other && p.row < q.row+q.height && q.row < p.row+p.height &&
                p.col < q.col+q.width && q.col < p.col+p.width) return false;
        }
        return true;
    }
    bool Contains(const std::wstring& id) const {
        for (auto& tile : tiles) if (tile.id == id) return true;
        return false;
    }
};
static Layout DefaultLayout() {
    Layout layout;
    for (auto& w : kWidgets) if (w.row >= 0)
        layout.tiles.push_back({std::wstring(L"custom/")+w.name,w.name,w.row,w.col,w.height,w.width});
    layout.tiles.push_back({cardhost::kPhoneLinkId,L"Phone Link",3,0,1,2});
    return layout;
}
static constexpr int kMaxCells = 16;
static constexpr size_t kLayoutCapacity = 131072;
static Layout LoadLayout() {
    std::vector<wchar_t> buffer(kLayoutCapacity);
    if (!Wh_GetStringValue(L"widgetLayoutV1",buffer.data(),buffer.size())) return DefaultLayout();
    std::wistringstream input(buffer.data());
    Layout layout;
    size_t count;
    if (!(input >> layout.rows >> layout.cols >> count) || layout.rows < 1 || layout.cols < 1 ||
        layout.rows > kMaxCells || layout.cols > kMaxCells || count > size_t(layout.rows*layout.cols)) return DefaultLayout();
    for (size_t i=0; i<count; ++i) {
        Placement p;
        if (!(input >> std::quoted(p.id) >> std::quoted(p.title) >> p.row >> p.col >> p.height >> p.width)
            || p.id.empty() || layout.Contains(p.id) || !layout.Fits(p)) return DefaultLayout();
        layout.tiles.push_back(p);
    }
    int labels=1;
    if (input >> labels) layout.showLabels=labels!=0;
    return layout;
}
static bool SaveLayout(const Layout& layout) {
    std::wostringstream out;
    out << layout.rows << L' ' << layout.cols << L' ' << layout.tiles.size() << L'\n';
    for (auto& p : layout.tiles)
        out << std::quoted(p.id) << L' ' << std::quoted(p.title) << L' ' << p.row << L' ' << p.col
            << L' ' << p.height << L' ' << p.width << L'\n';
    out << (layout.showLabels ? 1 : 0);
    auto data = out.str();
    return data.size() < kLayoutCapacity && Wh_SetStringValue(L"widgetLayoutV1",data.c_str());
}

static void SetCells(Grid const& g, const Layout& layout, double size) {
    g.RowDefinitions().Clear();
    g.ColumnDefinitions().Clear();
    for (int i=0; i<layout.rows; ++i) {
        RowDefinition row; row.Height({size,GridUnitType::Pixel}); g.RowDefinitions().Append(row);
    }
    for (int i=0; i<layout.cols; ++i) {
        ColumnDefinition col; col.Width({size,GridUnitType::Pixel});
        g.ColumnDefinitions().Append(col);
    }
}
static void Place(FrameworkElement const& el,const Placement& p) {
    Grid::SetRow(el,p.row); Grid::SetColumn(el,p.col);
    Grid::SetRowSpan(el,p.height); Grid::SetColumnSpan(el,p.width);
}
static constexpr double kCaptionBand=28;
static void RenderLayout(Grid const& grid, const Layout& layout) {
    grid.Tag(box_value(layout.showLabels));
    double caption=layout.showLabels?kCaptionBand:0;
    double side=layout.showLabels?kTile:152;
    SetCells(grid,layout,side);
    for (auto row:grid.RowDefinitions()) row.Height({side+caption,GridUnitType::Pixel});
    grid.ColumnSpacing(layout.showLabels?kColumnGap:20);
    grid.RowSpacing(layout.showLabels?kRowGap-caption:20);
    auto children = grid.Children();
    for (unsigned i=children.Size(); i>0; --i) {
        auto el=children.GetAt(i-1).as<FrameworkElement>();
        if(el.Name()==L"WH_WidgetCaption"){ children.RemoveAt(i-1); continue; }
        std::wstring id(unbox_value_or<hstring>(el.Tag(),L""));
        if (layout.Contains(id)) continue;
        if (id.find(L"custom/") != 0) cardhost::Detach(id);
        children.RemoveAt(i-1);
    }
    for (auto& p : layout.tiles) {
        try {
            FrameworkElement el{nullptr};
            for (auto child : children) {
                auto existing = child.as<FrameworkElement>();
                if (unbox_value_or<hstring>(existing.Tag(), L"") == p.id.c_str()) { el=existing; break; }
            }
            if(layout.showLabels) {
                TextBlock label;
                label.Name(L"WH_WidgetCaption"); label.Text(p.title); label.FontSize(12);
                label.TextTrimming(TextTrimming::CharacterEllipsis);
                label.TextAlignment(TextAlignment::Center); label.VerticalAlignment(VerticalAlignment::Bottom);
                label.Margin({4,0,4,1}); label.IsHitTestVisible(false);
                Place(label,p); children.Append(label);
            }
            const bool music = p.id == L"custom/Music";
            // Music controls and lyric timers depend on both tile dimensions.
            if (el && music && (Grid::GetColumnSpan(el) != p.width ||
                                Grid::GetRowSpan(el) != p.height)) {
                unsigned index;
                if (children.IndexOf(el, index)) children.RemoveAt(index);
                el = nullptr;
            }
            if (el) {
                el.Margin({0,0,0,caption});
                Place(el,p);
                continue;
            }
            const Widget* custom = nullptr;
            for (auto& w : kWidgets) if (p.id == std::wstring(L"custom/")+w.name) { custom=&w; break; }
            auto x = music ? BuildMusicWidget(p.width, p.height) : custom ? custom->build() : cardhost::TileXaml(p.id.c_str());
            x.insert(x.find_first_of(L" >"), kNs);
            el = Markup::XamlReader::Load(x).as<FrameworkElement>();
            el.Tag(box_value(hstring(p.id))); el.Margin({0,0,0,caption}); Place(el,p); children.Append(el);
            if (!custom) cardhost::Wire(el);
            else if (custom->wire) custom->wire(el);
            if (music && p.width > 1 && p.height > 1) lyrics::Wire(el);
        } catch (hresult_error const& e) { Wh_Log(L"Widget %s: %s",p.title.c_str(),e.message().c_str()); }
    }
}

static TextBlock Label(const std::wstring& text, double size) {
    TextBlock label; label.Text(text); label.FontSize(size);
    label.VerticalAlignment(VerticalAlignment::Center);
    return label;
}
static Button MakeButton(const wchar_t* text) {
    Button button; button.Content(box_value(hstring(text))); return button;
}

// The loaded editor page keeps its session alive. Its controls hold weak callbacks.
struct LayoutEditor : std::enable_shared_from_this<LayoutEditor> {
    Layout draft = LoadLayout();
    Grid live{nullptr}, page, canvas;
    weak_ref<Grid> host;
    event_token unloaded{};
    TextBlock status;
    int selected = -1, dragging = -1;
    static constexpr double cell = 96, gap = 4;

    void Message(const wchar_t* text) { status.Text(text); }
    using Vector3=Windows::Foundation::Numerics::float3;
    struct HomeState {
        UIElement element;
        Windows::UI::Composition::Visual visual;
        Vector3 scale,center;
        float opacity;
        bool hitTest;
    };
    bool closing=false,finished=false;
    Vector3 editorScale{1,1,1};
    std::vector<HomeState> home;
    Canvas viewportLayer;
    Grid editorFrame;
    Media::ScaleTransform hostCorrection;
    Windows::Foundation::Rect visible{};
    bool hasViewport=false;

    void FitPage() {
        double width=viewportLayer.ActualWidth(), height=viewportLayer.ActualHeight();
        if (width<=0 || height<=0) return;
        double left=0, top=0, right=width, bottom=height;
        if (hasViewport) {
            left=std::clamp<double>(visible.X,0,width);
            top=std::clamp<double>(visible.Y,0,height);
            right=std::clamp<double>(double(visible.X)+visible.Width,left,width);
            bottom=std::clamp<double>(double(visible.Y)+visible.Height,top,height);
        }
        // Start can magnify the All Apps host independently of display DPI.
        // Measure its XAML units against the launcher root, in logical pixels.
        auto root=viewportLayer.XamlRoot();
        if (!root || !root.Content()) return;
        auto transform=viewportLayer.TransformToVisual(root.Content());
        auto origin=transform.TransformPoint({0,0});
        auto x=transform.TransformPoint({64,0}), y=transform.TransformPoint({0,64});
        double sx=std::hypot(x.X-origin.X,x.Y-origin.Y)/64;
        double sy=std::hypot(y.X-origin.X,y.Y-origin.Y)/64;
        if (!(sx>0 && sy>0)) return;
        hostCorrection.ScaleX(1/sx); hostCorrection.ScaleY(1/sy);
        Canvas::SetLeft(editorFrame,left); Canvas::SetTop(editorFrame,top);
        editorFrame.Width((right-left)*sx); editorFrame.Height((bottom-top)*sy);
    }
    static Button Action(const wchar_t* glyph,const wchar_t* name,bool showName=false) {
        Button button;
        button.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        button.BorderThickness({0,0,0,0});
        button.Padding({7,4,7,4});
        FontIcon icon; icon.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
        icon.Glyph(glyph); icon.FontSize(13);
        StackPanel content; content.Orientation(Orientation::Horizontal); content.Spacing(6);
        content.Children().Append(icon);
        if (showName) content.Children().Append(Label(name,12));
        button.Content(content);
        Automation::AutomationProperties::SetName(button,name);
        ToolTipService::SetToolTip(button,box_value(hstring(name)));
        return button;
    }
    enum class Gesture { Move, Width, Height };
    // Track the pointer in board coordinates even when it leaves the original cell.
    // Commit on release, after routed input has finished using the old controls.
    void Track(Grid const& hit,int index,Gesture kind) {
        struct Capture {
            bool active=false;
            uint32_t pointer=0;
            Windows::Foundation::Point origin{};
        };
        auto state=std::make_shared<Capture>();
        auto weak=weak_from_this();
        hit.ManipulationMode(Input::ManipulationModes::None);
        hit.PointerPressed([weak,state](auto const& sender,Input::PointerRoutedEventArgs const& e){
            auto session=weak.lock();
            if (!session || state->active) return;
            auto point=e.GetCurrentPoint(session->canvas);
            if (!point.Properties().IsLeftButtonPressed()) return;
            auto target=sender.template as<Grid>();
            if (!target.CapturePointer(e.Pointer())) return;
            state->active=true; state->pointer=e.Pointer().PointerId();
            state->origin=point.Position(); e.Handled(true);
        });
        auto delta=[state](Windows::Foundation::Point point){
            return std::pair<int,int>{(int)std::round((point.X-state->origin.X)/(cell+gap)),
                                      (int)std::round((point.Y-state->origin.Y)/(cell+gap))};
        };
        hit.PointerMoved([weak,state,delta,index,kind](auto&&,Input::PointerRoutedEventArgs const& e){
            auto session=weak.lock();
            if (!session || !state->active || state->pointer!=e.Pointer().PointerId() ||
                index>=(int)session->draft.tiles.size()) return;
            auto [dx,dy]=delta(e.GetCurrentPoint(session->canvas).Position());
            const auto& tile=session->draft.tiles[index];
            if(kind==Gesture::Move)
                session->status.Text(L"Row "+std::to_wstring(tile.row+dy+1)+L" · Column "+std::to_wstring(tile.col+dx+1));
            else session->status.Text(std::to_wstring(tile.width+(kind==Gesture::Width?dx:0))+L" × "+
                                      std::to_wstring(tile.height+(kind==Gesture::Height?dy:0)));
            e.Handled(true);
        });
        hit.PointerReleased([weak,state,delta,index,kind](auto const& sender,Input::PointerRoutedEventArgs const& e){
            auto session=weak.lock();
            if (!session || !state->active || state->pointer!=e.Pointer().PointerId()) return;
            auto [dx,dy]=delta(e.GetCurrentPoint(session->canvas).Position());
            state->active=false; e.Handled(true);
            sender.template as<Grid>().ReleasePointerCapture(e.Pointer());
            if(index>=(int)session->draft.tiles.size()) return;
            auto original=session->draft.tiles[index];
            session->canvas.Dispatcher().RunAsync(CoreDispatcherPriority::Normal,[weak,index,kind,dx,dy,original]{
                auto s=weak.lock();
                if(!s || !s->page.IsLoaded() || index>=(int)s->draft.tiles.size() || s->draft.tiles[index].id!=original.id) return;
                s->selected=index;
                if(kind==Gesture::Move){ s->dragging=index; s->Move(original.row+dy,original.col+dx); return; }
                auto next=original;
                if(kind==Gesture::Width) next.width+=dx; else next.height+=dy;
                if(!next.AllowedSize() || !s->draft.Fits(next,index)){s->Message(L"This size does not fit here.");return;}
                s->draft.tiles[index]=next; s->Draw();
            });
        });
        auto cancel=[state](auto&&,Input::PointerRoutedEventArgs const& e){
            if(state->pointer==e.Pointer().PointerId()) state->active=false;
        };
        hit.PointerCanceled(cancel); hit.PointerCaptureLost(cancel);
    }
    void Grip(Grid const& frame,int index,bool horizontal) {
        Grid hit;
        hit.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        Border grip;
        grip.Background(Media::SolidColorBrush(Windows::UI::Color{180,150,150,150}));
        grip.CornerRadius({2,2,2,2});
        grip.Width(horizontal?3:24); grip.Height(horizontal?24:3);
        grip.HorizontalAlignment(HorizontalAlignment::Center);
        grip.VerticalAlignment(VerticalAlignment::Center);
        hit.Children().Append(grip);
        if (horizontal) { hit.Width(16); hit.HorizontalAlignment(HorizontalAlignment::Right); }
        else { hit.Height(16); hit.VerticalAlignment(VerticalAlignment::Bottom); }
        Track(hit,index,horizontal?Gesture::Width:Gesture::Height);
        frame.Children().Append(hit);
    }
    void Draw() {
        canvas.Children().Clear();
        SetCells(canvas,draft,cell);
        for (int r=0; r<draft.rows; ++r) for (int c=0; c<draft.cols; ++c) {
            if (!draft.Fits({L"",L"",r,c,1,1})) continue;
            auto add=Action(L"\uE710",L"Add widget");
            add.HorizontalAlignment(HorizontalAlignment::Stretch); add.VerticalAlignment(VerticalAlignment::Stretch);
            add.CornerRadius({6,6,6,6});
            add.Background(Media::SolidColorBrush(Windows::UI::Color{32,128,128,128}));
            add.Click([weak=weak_from_this(),r,c](Windows::Foundation::IInspectable const& sender,auto&&){
                if (auto session=weak.lock()) {
                    MenuFlyout menu;
                    session->PopulateMenu(menu,r,c);
                    menu.ShowAt(sender.as<Button>());
                }
            });
            Grid::SetRow(add,r); Grid::SetColumn(add,c); canvas.Children().Append(add);
        }
        for (int i=0; i<(int)draft.tiles.size(); ++i) {
            const auto& p = draft.tiles[i];
            Button tile;
            auto title = Label(p.title,12); title.TextWrapping(TextWrapping::Wrap);
            tile.Content(title); tile.HorizontalAlignment(HorizontalAlignment::Stretch);
            tile.VerticalAlignment(VerticalAlignment::Stretch);
            if (selected == i) tile.BorderThickness({3,3,3,3});
            Grid frame; Place(frame,p); canvas.Children().Append(frame);
            frame.Children().Append(tile);
            Grid surface;
            surface.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
            Track(surface,i,Gesture::Move); frame.Children().Append(surface);
            if (selected==i) {
                Grip(frame,i,true); Grip(frame,i,false);
                auto remove=Action(L"\uE738",L"Remove widget");
                remove.Width(24); remove.Height(24); remove.MinWidth(0); remove.MinHeight(0);
                remove.Padding({0,0,0,0}); remove.Margin({4,4,0,0});
                remove.CornerRadius({12,12,12,12});
                remove.Background(Media::SolidColorBrush(Windows::UI::Color{255,184,36,48}));
                remove.Foreground(Media::SolidColorBrush(Windows::UI::Colors::White()));
                remove.HorizontalAlignment(HorizontalAlignment::Left); remove.VerticalAlignment(VerticalAlignment::Top);
                remove.Click([weak=weak_from_this(),i](auto&&,auto&&){
                    if (auto session=weak.lock()) {
                        session->draft.tiles.erase(session->draft.tiles.begin()+i);
                        session->selected=-1; session->Draw();
                    }
                });
                frame.Children().Append(remove);
            }
            auto weak = weak_from_this();
            tile.Click([weak,i](auto&&,auto&&){ if (auto s=weak.lock()) { s->selected=i; s->Draw(); } });

        }
        std::wstring text=std::to_wstring(draft.rows)+L" rows × "+std::to_wstring(draft.cols)+L" columns";
        if (selected>=0) {
            auto& p=draft.tiles[selected];
            text+=L"   ·   "+p.title+L"   "+std::to_wstring(p.width)+L" × "+std::to_wstring(p.height);
        }
        status.Text(text);
    }
    void Move(int row,int col) {
        int i=dragging; dragging=-1;
        if (i<0 || i>=(int)draft.tiles.size()) return;
        auto p=draft.tiles[i]; p.row=row; p.col=col;
        if (!draft.Fits(p,i)) {
            int target=-1;
            for (int j=0;j<(int)draft.tiles.size();++j) {
                auto& q=draft.tiles[j];
                if (j!=i && row>=q.row && row<q.row+q.height && col>=q.col && col<q.col+q.width) { target=j; break; }
            }
            if (target<0) { Message(L"Drop the widget where its full size fits."); return; }
            auto q=draft.tiles[target];
            p.row=q.row; p.col=q.col;
            q.row=draft.tiles[i].row; q.col=draft.tiles[i].col;
            if (!draft.Fits(p,i,target) || !draft.Fits(q,i,target) ||
                (p.row<q.row+q.height && q.row<p.row+p.height && p.col<q.col+q.width && q.col<p.col+p.width)) {
                Message(L"These widgets do not fit in each other's positions."); return;
            }
            draft.tiles[target]=q;
        }
        draft.tiles[i]=p; selected=i; Draw();
    }
    void ResizeGrid(int dy,int dx) {
        int rows=draft.rows+dy, cols=draft.cols+dx;
        if (rows<1 || cols<1 || rows>kMaxCells || cols>kMaxCells) {
            Message(L"Choose between 1 and 16 rows or columns."); return;
        }
        for (const auto& tile:draft.tiles) {
            if (tile.row+tile.height>rows || tile.col+tile.width>cols) {
                Message(L"Move or remove widgets in the last row or column first."); return;
            }
        }
        draft.rows=rows; draft.cols=cols;
        Draw();
    }
    void PopulateMenu(MenuFlyout const& menu,int row,int col) {
        menu.Items().Clear();
        MenuFlyoutSubItem custom,native;
        custom.Text(L"Custom Widgets"); native.Text(L"Native Widgets");
        auto item=[&](MenuFlyoutSubItem const& group,Placement tile,const std::wstring& label){
            MenuFlyoutItem choice; choice.Text(label);
            choice.IsEnabled(!draft.Contains(tile.id) && draft.Fits(tile));
            choice.Click([weak=weak_from_this(),tile](auto&&,auto&&){
                if(auto s=weak.lock(); s && !s->draft.Contains(tile.id) && s->draft.Fits(tile)){
                    s->draft.tiles.push_back(tile); s->selected=(int)s->draft.tiles.size()-1;
                    s->canvas.Dispatcher().RunAsync(CoreDispatcherPriority::Normal,[weak]{if(auto session=weak.lock()) session->Draw();});
                }
            });
            group.Items().Append(choice);
        };
        for(auto& w:kWidgets) item(custom,{std::wstring(L"custom/")+w.name,w.name,row,col,w.height,w.width},w.name);
        for(auto& w:cardhost::Catalog()) if(!w.type){
            auto name=w.title.empty()?w.id:w.title;
            item(native,{w.id,name,row,col,1,2},w.provider.empty()?name:name+L" ("+w.provider+L")");
        }
        if(!native.Items().Size()){
            MenuFlyoutItem empty;empty.Text(L"No native widgets available");empty.IsEnabled(false);native.Items().Append(empty);
        }
        menu.Items().Append(custom);menu.Items().Append(native);
    }
    static void Animate(Windows::UI::Composition::Visual const& visual,Vector3 base,
                        float from,float to,float alphaFrom,float alphaTo) {
        auto comp=visual.Compositor();
        auto ease=comp.CreateCubicBezierEasingFunction({0.2f,0.0f},{0.2f,1.0f});
        auto zoom=comp.CreateVector3KeyFrameAnimation();
        zoom.InsertKeyFrame(0,{base.x*from,base.y*from,base.z});
        zoom.InsertKeyFrame(1,{base.x*to,base.y*to,base.z},ease);
        auto fade=comp.CreateScalarKeyFrameAnimation();
        fade.InsertKeyFrame(0,alphaFrom); fade.InsertKeyFrame(1,alphaTo,ease);
        zoom.Duration(std::chrono::milliseconds(320)); fade.Duration(std::chrono::milliseconds(180));
        visual.StartAnimation(L"Scale",zoom); visual.StartAnimation(L"Opacity",fade);
    }
    void Transition(bool leaving) {
        auto editor=Hosting::ElementCompositionPreview::GetElementVisual(page);
        auto batch=editor.Compositor().CreateScopedBatch(Windows::UI::Composition::CompositionBatchTypes::Animation);
        // Use the same on-screen pivot for every sibling in a split Start layout.
        // Capture it before any layer moves, and retain it for the reverse transition.
        if (!leaving) {
            for(auto& layer:home) {
                auto center=page.TransformToVisual(layer.element).TransformPoint(
                    {(float)page.ActualWidth()/2,(float)page.ActualHeight()/2});
                layer.visual.CenterPoint({center.X,center.Y,0});
            }
        }
        for(auto& layer:home) {
            Animate(layer.visual,layer.scale,leaving?0.68f:1.f,leaving?1.f:0.68f,
                    leaving?0.f:layer.opacity,leaving?layer.opacity:0.f);
        }
        if(!leaving) editorScale=editor.Scale();
        editor.CenterPoint({(float)page.ActualWidth()/2,(float)page.ActualHeight()/2,0});
        Animate(editor,editorScale,leaving?1.f:1.65f,leaving?1.65f:1.f,leaving?1.f:0.f,leaving?0.f:1.f);
        if(leaving) batch.Completed([weak=weak_from_this()](auto&&,auto&&){if(auto s=weak.lock())s->FinishClose();});
        batch.End();
    }
    void Close() {
        if(closing || finished) return;
        closing=true; page.IsHitTestVisible(false); Transition(true);
    }
    void FinishClose() {
        if(finished) return;
        finished=true;
        page.Unloaded(unloaded);
        for (auto& saved:home) {
            saved.visual.StopAnimation(L"Scale"); saved.visual.StopAnimation(L"Opacity");
            saved.visual.CenterPoint(saved.center); saved.visual.Scale(saved.scale); saved.visual.Opacity(saved.opacity);
            saved.element.IsHitTestVisible(saved.hitTest);
        }
        home.clear();
        if (auto parent = host.get()) {
            uint32_t index;
            if (parent.Children().IndexOf(viewportLayer,index)) parent.Children().RemoveAt(index);
        }
    }
    void Open(Grid const& widgets) {
        live=widgets;
        Grid parent{nullptr};
        FrameworkElement branch{nullptr}, viewport{nullptr};
        Grid viewportGrid{nullptr};
        // The styler puts both scrolling panes in this wrapper. The stock
        // layout instead exposes the complete list as the AllAppsGrid control.
        for (DependencyObject node=live; node; node=Media::VisualTreeHelper::GetParent(node)) {
            auto el=node.try_as<FrameworkElement>();
            if (!el) continue;
            if (el.Name()==L"SideBySidePinnedWrapper" && (parent=el.try_as<Grid>())) {
                branch=nullptr; break;
            }
            // Older templates can expose just the scrolling viewport. Its
            // presenter already has the exact bounds between search and footer.
            if (el.try_as<ScrollContentPresenter>()) {
                auto owner=Media::VisualTreeHelper::GetParent(el).try_as<Grid>();
                if (owner) { viewport=el; viewportGrid=owner; }
            }
            if (el.Name()==L"AllAppsGrid") branch=el;
            if (branch && el!=branch) {
                parent=el.try_as<Grid>();
                if (parent) break;
                branch=el;
            }
        }
        if (!parent && viewportGrid) { parent=viewportGrid; branch=viewport; }
        if (!parent) { Wh_Log(L"No Start content grid for the widget editor"); return; }
        for (auto child : parent.Children()) {
            auto existing=child.try_as<FrameworkElement>();
            if (existing && existing.Name()==L"WH_WidgetEditor") return;
        }
        host=make_weak(parent);
        viewportLayer.Name(L"WH_WidgetEditor");
        Grid::SetRowSpan(viewportLayer,std::max(1,(int)parent.RowDefinitions().Size()));
        Grid::SetColumnSpan(viewportLayer,std::max(1,(int)parent.ColumnDefinitions().Size()));
        if (branch) {
            Grid::SetRow(viewportLayer,Grid::GetRow(branch)); Grid::SetColumn(viewportLayer,Grid::GetColumn(branch));
            Grid::SetRowSpan(viewportLayer,Grid::GetRowSpan(branch)); Grid::SetColumnSpan(viewportLayer,Grid::GetColumnSpan(branch));
            viewportLayer.Margin(branch.Margin());
        }
        Canvas::SetZIndex(viewportLayer,10000);
        page.TabFocusNavigation(Input::KeyboardNavigationMode::Cycle);
        page.RequestedTheme(live.ActualTheme());
        page.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        page.Padding({24,12,24,12});
        RowDefinition top; top.Height(GridLengthHelper::Auto()); page.RowDefinitions().Append(top);
        RowDefinition rest; rest.Height({1,GridUnitType::Star}); page.RowDefinitions().Append(rest);
        Grid header; Canvas::SetZIndex(header,1); page.Children().Append(header);
        auto heading=Label(L"Edit widgets",14); heading.HorizontalAlignment(HorizontalAlignment::Left);
        header.Children().Append(heading);
        StackPanel actions; actions.Orientation(Orientation::Horizontal);
        actions.HorizontalAlignment(HorizontalAlignment::Right); header.Children().Append(actions);
        auto done=Action(L"\uE73E",L"Done",true), discard=Action(L"\uE733",L"Discard",true);
        done.Click([weak=weak_from_this()](auto&&,auto&&){
            if(auto session=weak.lock()){
                if(!SaveLayout(session->draft)){ session->Message(L"Could not save the layout."); return; }
                RenderLayout(session->live,session->draft); session->Close();
            }
        });
        discard.Click([weak=weak_from_this()](auto&&,auto&&){if(auto session=weak.lock()) session->Close();});
        CheckBox labels;
        labels.Content(box_value(L"Show labels")); labels.FontSize(12); labels.MinWidth(0);
        labels.IsChecked(draft.showLabels);
        labels.Click([weak=weak_from_this()](auto const& sender,auto&&){
            if(auto session=weak.lock()) session->draft.showLabels=sender.template as<CheckBox>().IsChecked().Value();
        });
        for (Control control : {labels.as<Control>(), done.as<Control>(), discard.as<Control>()}) {
            control.VerticalAlignment(VerticalAlignment::Center);
            control.VerticalContentAlignment(VerticalAlignment::Center);
            control.MinHeight(36);
            control.Padding({7,8,7,8});
        }
        actions.Children().Append(labels);
        actions.Children().Append(done); actions.Children().Append(discard);
        ScrollViewer scroller; scroller.HorizontalScrollMode(ScrollMode::Enabled);
        scroller.VerticalScrollMode(ScrollMode::Enabled);
        scroller.ZoomMode(ZoomMode::Disabled);
        scroller.HorizontalScrollBarVisibility(ScrollBarVisibility::Visible);
        scroller.VerticalScrollBarVisibility(ScrollBarVisibility::Visible);
        scroller.SizeChanged([](auto const& sender,SizeChangedEventArgs const& e){
            Media::RectangleGeometry bounds;
            auto size=e.NewSize(); bounds.Rect({0,0,size.Width,size.Height});
            sender.template as<ScrollViewer>().Clip(bounds);
        });
        Grid::SetRow(scroller,1); page.Children().Append(scroller);
        canvas.HorizontalAlignment(HorizontalAlignment::Left); canvas.VerticalAlignment(VerticalAlignment::Top);
        canvas.RowSpacing(gap); canvas.ColumnSpacing(gap);
        canvas.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
        scroller.HorizontalContentAlignment(HorizontalAlignment::Center);
        scroller.VerticalContentAlignment(VerticalAlignment::Center);
        Grid board; board.HorizontalAlignment(HorizontalAlignment::Center); board.VerticalAlignment(VerticalAlignment::Center);
        for(int i=0;i<3;++i){ RowDefinition r;r.Height(GridLengthHelper::Auto());board.RowDefinitions().Append(r); }
        for(int i=0;i<2;++i){ ColumnDefinition c;c.Width(GridLengthHelper::Auto());board.ColumnDefinitions().Append(c); }
        status.FontSize(12); status.Margin({0,0,0,6}); board.Children().Append(status);
        Grid::SetRow(canvas,1); board.Children().Append(canvas);
        auto rail=[&](bool columns){
            StackPanel buttons;
            buttons.Orientation(columns?Orientation::Vertical:Orientation::Horizontal);
            buttons.HorizontalAlignment(HorizontalAlignment::Center); buttons.VerticalAlignment(VerticalAlignment::Center);
            for(int delta:{-1,1}){
                auto button=Action(columns?(delta<0?L"\uE76B":L"\uE76C"):(delta<0?L"\uE70E":L"\uE70D"),
                    columns?(delta<0?L"Remove column":L"Add column"):(delta<0?L"Remove row":L"Add row"));
                button.Click([weak=weak_from_this(),columns,delta](auto&&,auto&&){
                    if(auto session=weak.lock()) session->ResizeGrid(columns?0:delta,columns?delta:0);
                });
                buttons.Children().Append(button);
            }
            Grid::SetRow(buttons,columns?1:2); Grid::SetColumn(buttons,columns?1:0);
            board.Children().Append(buttons);
        };
        rail(true); rail(false); scroller.Content(board);
        auto weak=weak_from_this();
        Draw();
        page.KeyDown([weak](auto&&,Input::KeyRoutedEventArgs const& e){
            if (e.Key()==Windows::System::VirtualKey::Escape) {
                if (auto session=weak.lock()) { e.Handled(true); session->Close(); }
            }
        });
        for (auto child:parent.Children()) {
            if ((!branch || child==branch) && child.Visibility()==Visibility::Visible) {
                auto visual=Hosting::ElementCompositionPreview::GetElementVisual(child);
                home.push_back({child,visual,visual.Scale(),visual.CenterPoint(),visual.Opacity(),child.IsHitTestVisible()});
            }
        }
        // Canvas contributes no desired size to the shell. Preserve the home
        // layout so opening the editor cannot enlarge or collapse its viewport.
        viewportLayer.SizeChanged([weak](auto&&,auto&&){ if(auto s=weak.lock()) s->FitPage(); });
        viewportLayer.EffectiveViewportChanged([weak](auto&&,EffectiveViewportChangedEventArgs const& e){
            if(auto s=weak.lock()){
                s->visible=e.EffectiveViewport(); s->hasViewport=true; s->FitPage();
            }
        });
        editorFrame.RenderTransform(hostCorrection);
        editorFrame.Children().Append(page);
        viewportLayer.Children().Append(editorFrame);
        parent.Children().Append(viewportLayer);
        for(auto& saved:home) saved.element.IsHitTestVisible(false);
        viewportLayer.UpdateLayout(); FitPage(); page.UpdateLayout(); Transition(false);
        unloaded=page.Unloaded([self=shared_from_this()](auto&&,auto&&){ self->FinishClose(); });
        done.Focus(FocusState::Programmatic);
    }
};
static StackPanel BuildSection(TextBlock const& heading) {
    StackPanel section;
    section.Name(L"WH_WidgetSection");
    // Make the padded sides hit-testable so wheel events reach the page.
    section.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
    section.Spacing(12);
    section.Margin({0,12,0,20});
    Grid bar,widgets;
    widgets.Name(kRootName); widgets.ColumnSpacing(kColumnGap); widgets.RowSpacing(kRowGap);
    widgets.HorizontalAlignment(HorizontalAlignment::Left);
    // The shell can put the heading inset on a nested template rather than on
    // the Recommended section itself. Measure it in our section's coordinates.
    section.LayoutUpdated([owner=make_weak(section), reference=make_weak(heading)](auto&&,auto&&){
        auto panel=owner.get();
        auto label=reference.get();
        if (!panel || !label || !label.IsLoaded() || panel.ActualWidth()<=0) return;
        try {
            double inset=label.TransformToVisual(panel).TransformPoint({0,0}).X;
            if (inset<0 || inset>=panel.ActualWidth()/2) return;
            if (std::abs(panel.Padding().Left-inset)>0.5)
                panel.Padding({inset,0,inset,0});
        } catch (hresult_error const&) {}
    });
    auto title=Label(L"Widgets",heading.FontSize());
    title.FontWeight(heading.FontWeight());
    title.HorizontalAlignment(HorizontalAlignment::Left);
    bar.Children().Append(title);
    auto edit=MakeButton(L"Edit widgets");
    StackPanel caption; caption.Orientation(Orientation::Horizontal); caption.Spacing(6);
    FontIcon pencil; pencil.FontFamily(Media::FontFamily(L"Segoe Fluent Icons")); pencil.Glyph(L"\uE70F"); pencil.FontSize(14);
    caption.Children().Append(pencil); caption.Children().Append(Label(L"Edit widgets",13));
    edit.Content(caption); edit.HorizontalAlignment(HorizontalAlignment::Right);
    edit.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent())); edit.BorderThickness({0,0,0,0});
    edit.Click([weak=make_weak(widgets)](auto&&,auto&&){
        if (auto g=weak.get()) {
            try { std::make_shared<LayoutEditor>()->Open(g); }
            catch(hresult_error const& e){ Wh_Log(L"Opening widget editor: %s",e.message().c_str()); }
        }
    });
    bar.Children().Append(edit);
    ScrollViewer strip;
    strip.HorizontalScrollMode(ScrollMode::Enabled);
    strip.HorizontalScrollBarVisibility(ScrollBarVisibility::Auto);
    strip.VerticalScrollMode(ScrollMode::Disabled);
    strip.VerticalScrollBarVisibility(ScrollBarVisibility::Disabled);
    strip.ZoomMode(ZoomMode::Disabled);
    // Include gaps in the grid's wheel target. Nested controls get first
    // chance at the event, and the side padding is outside this route.
    widgets.Background(Media::SolidColorBrush(Windows::UI::Colors::Transparent()));
    widgets.PointerWheelChanged([weak=make_weak(strip)](auto const&, Input::PointerRoutedEventArgs const& e){
        auto viewer=weak.get();
        if (!viewer || viewer.ScrollableWidth()<=0) return;
        auto props=e.GetCurrentPoint(viewer).Properties();
        if (props.IsHorizontalMouseWheel()) return;
        double offset=viewer.HorizontalOffset()-props.MouseWheelDelta()*48.0/WHEEL_DELTA;
        viewer.ChangeView(std::clamp(offset,0.0,viewer.ScrollableWidth()),nullptr,nullptr,true);
        e.Handled(true);
    });
    strip.Content(widgets);
    section.Children().Append(bar); section.Children().Append(strip);
    RenderLayout(widgets,LoadLayout());
    return section;
}

// Locate a section boundary using actual ancestors, including templates supplied by stylers.
static bool InsertSection(FrameworkElement const& recommended, TextBlock const& heading) {
    auto branch=recommended;
    while (auto parent=Media::VisualTreeHelper::GetParent(branch)) {
        auto panel=parent.try_as<Panel>();
        uint32_t index=0;
        if (panel && panel.Children().IndexOf(branch,index)) {
            auto stack=panel.try_as<StackPanel>();
            auto grid=panel.try_as<Grid>();
            if (stack && stack.Orientation()==Orientation::Vertical) {
                auto section=BuildSection(heading);
                auto margin=branch.Margin(); section.Margin({margin.Left,12,margin.Right,20});
                stack.Children().InsertAt(index,section);
                return true;
            }
            if (grid && grid.RowDefinitions().Size() && (Grid::GetRow(branch)>0 ||
                branch.Name()==L"TopLevelSuggestionsRoot" || branch.Name()==L"TopLevelSuggestionsListHeader")) {
                int row=Grid::GetRow(branch);
                if (row >= (int)grid.RowDefinitions().Size()) return false;
                auto section=BuildSection(heading);
                Grid::SetColumn(section,Grid::GetColumn(branch));
                Grid::SetColumnSpan(section,Grid::GetColumnSpan(branch));
                auto margin=branch.Margin(); section.Margin({margin.Left,12,margin.Right,20});
                RowDefinition def; def.Height(GridLengthHelper::Auto());
                grid.RowDefinitions().InsertAt(row,def);
                for (auto child:grid.Children()) {
                    auto el=child.try_as<FrameworkElement>(); if(!el) continue;
                    int start=Grid::GetRow(el),span=Grid::GetRowSpan(el);
                    if(start>=row) Grid::SetRow(el,start+1);
                    else if(start+span>row) Grid::SetRowSpan(el,span+1);
                }
                Grid::SetRow(section,row); grid.Children().Append(section);
                return true;
            }
        }
        branch=parent.try_as<FrameworkElement>(); if(!branch) break;
    }
    return false;
}
static void EnsureClips(Grid const& wr) {
    for (auto c : wr.Children()) {
        auto el = c.try_as<FrameworkElement>();
        if (!el || el.Name()==L"WH_WidgetCaption" || el.ActualWidth() == 0) continue;
        auto vis = Hosting::ElementCompositionPreview::GetElementVisual(el);
        auto clip=vis.Clip().try_as<Windows::UI::Composition::RectangleClip>();
        if (clip && clip.Right()==(float)el.ActualWidth() && clip.Bottom()==(float)el.ActualHeight()) continue;
        Windows::Foundation::Numerics::float2 r{8, 8};
        vis.Clip(vis.Compositor().CreateRectangleClip(0, 0, (float)el.ActualWidth(), (float)el.ActualHeight(), r, r, r, r));
    }
}

static FrameworkElement FindNamed(DependencyObject o, std::wstring_view name) {
    if (auto fe = o.try_as<FrameworkElement>()) {
        if (std::wstring_view(fe.Name()) == name) return fe;
    }
    int count = Media::VisualTreeHelper::GetChildrenCount(o);
    for (int i = 0; i < count; i++) {
        if (auto r = FindNamed(Media::VisualTreeHelper::GetChild(o, i), name)) return r;
    }
    return nullptr;
}

static void UpdateClock(Grid const& wr) {
    auto time = FindNamed(wr, L"ClockTime").try_as<TextBlock>();
    auto date = FindNamed(wr, L"ClockDate").try_as<TextBlock>();
    if (!time || !date) return;

    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t t[16];
    swprintf_s(t, L"%02u:%02u", st.wHour, st.wMinute);   // 24h, like the template
    wchar_t d[64];
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, L"ddd, MMM d", d, ARRAYSIZE(d), nullptr);

    if (time.Text() != t) time.Text(t);
    if (date.Text() != d) date.Text(d);
}

// Sample the actual CategoryControl face, excluding its caption. Coordinates
// relative to the widget grid account for independent scaling of the two panes.
static void CategoryFaces(DependencyObject const& node,Grid const& widgets,
                          std::vector<Windows::Foundation::Rect>& faces) {
    if(faces.size()>=12 || node==widgets) return;
    if(auto grid=node.try_as<Grid>(); grid && grid.Name()==L"RootGrid") {
        auto owner=Media::VisualTreeHelper::GetParent(grid);
        if(owner && std::wstring_view(get_class_name(owner)).ends_with(L".CategoryControl")) {
            for(auto child:grid.Children()) {
                auto face=child.try_as<Border>();
                if(!face || face.Visibility()!=Visibility::Visible || face.ActualWidth()<1) continue;
                auto rect=face.TransformToVisual(widgets).TransformBounds(
                    {0,0,(float)face.ActualWidth(),(float)face.ActualHeight()});
                if(rect.Width>=48 && std::abs(rect.Width-rect.Height)<3) {
                    faces.push_back(rect); break;
                }
            }
            return;
        }
    }
    for(int i=0,n=Media::VisualTreeHelper::GetChildrenCount(node);i<n && faces.size()<12;++i)
        CategoryFaces(Media::VisualTreeHelper::GetChild(node,i),widgets,faces);
}
static void MatchCategoryGrid(UIElement const& root,Grid const& widgets) {
    if(!unbox_value_or<bool>(widgets.Tag(),true)) return;
    static thread_local ULONGLONG next=0;
    auto now=GetTickCount64(); if(now<next) return;
    next=now+5000;
    std::vector<Windows::Foundation::Rect> faces;
    CategoryFaces(root,widgets,faces);
    if(faces.empty()) return;
    double side=faces.front().Width;
    double horizontal=10000,vertical=10000;
    for(auto& a:faces) for(auto& b:faces) {
        if(std::abs(a.Y-b.Y)<2 && b.X-a.X>=side-1)
            horizontal=std::min(horizontal,(double)(b.X-a.X)-side);
        if(std::abs(a.X-b.X)<2 && b.Y-a.Y>=side-1)
            vertical=std::min(vertical,(double)(b.Y-a.Y)-side);
    }
    for(auto col:widgets.ColumnDefinitions()) if(std::abs(col.Width().Value-side)>0.5) col.Width({side,GridUnitType::Pixel});
    for(auto row:widgets.RowDefinitions()) if(std::abs(row.Height().Value-side-kCaptionBand)>0.5) row.Height({side+kCaptionBand,GridUnitType::Pixel});
    if(horizontal>=0 && horizontal<side) widgets.ColumnSpacing(horizontal);
    if(vertical>=0 && vertical<side) widgets.RowSpacing(std::max(0.0,vertical-kCaptionBand));
}

static void Apply(UIElement root) {
    auto section=FindNamed(root,L"WH_WidgetSection").try_as<StackPanel>();
    if (!section) {
        auto heading=FindNamed(root,L"TopLevelSuggestionsListHeaderText").try_as<TextBlock>();
        if (!heading) return;
        auto anchor=FindNamed(root,L"TopLevelSuggestionsRoot");
        if (!anchor) anchor=FindNamed(root,L"TopLevelSuggestionsListHeader");
        if (anchor) InsertSection(anchor,heading);
        return;
    }
    auto widgets=section.Children().GetAt(1).as<ScrollViewer>().Content().as<Grid>();
    if (widgets && widgets.ActualWidth()>0) {
        MatchCategoryGrid(root,widgets);
        EnsureClips(widgets);
        UpdateClock(widgets);
    }
}

// ---------- Mod plumbing ----------
static std::atomic<bool> g_stop{false};
static std::thread g_thread;

static void Worker() {
    try { init_apartment(apartment_type::multi_threaded); } catch (...) {}
    while (!g_stop) {
        try {
            for (auto view : CoreApplication::Views()) {
                view.Dispatcher().RunAsync(CoreDispatcherPriority::Normal, [] {
                    try {
                        if (auto root = Window::Current().Content()) Apply(root);
                    } catch (...) {}
                });
            }
        } catch (...) {}
        for (int i = 0; i < 10 && !g_stop; i++) Sleep(100);
    }
}

void RestartStartMenu() {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return;
    }

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(hSnapshot, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"StartMenuExperienceHost.exe") == 0) {
                HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                if (hProcess) {
                    TerminateProcess(hProcess, 0);
                    CloseHandle(hProcess);
                }
            }
        } while (Process32NextW(hSnapshot, &pe));
    }

    CloseHandle(hSnapshot);
}

static bool g_isStartHost = false;

static bool IsStartHostProcess() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    const wchar_t* name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    return _wcsicmp(name, L"StartMenuExperienceHost.exe") == 0;
}

BOOL Wh_ModInit() {
    g_isStartHost = IsStartHostProcess();
    sysstats::LoadSettings();

    if (!g_isStartHost) {
        // Explorer hosts the stats collector and the wallpaper folder dialog.
        Wh_Log(L"Init in explorer.exe (stats collector)");
        if (!sysstats::Start(false)) return FALSE;
        wallpaper::pickerThread = std::thread(wallpaper::PickerWorker);
        return TRUE;
    }

    Wh_Log(L"Init in the Start menu process");
    weatherw::LoadSettings();
    g_thread = std::thread(Worker);
    sysstats::Start(true);
    lyrics::LoadSettings();
    mediaw::Start();
    weatherw::Start();
    cardhost::Start();
    return TRUE;
}

void Wh_ModSettingsChanged() {
    sysstats::LoadSettings();
    if (g_isStartHost) {
        lyrics::LoadSettings();
        weatherw::SettingsChanged();
        ++wallpaper::settingsVersion;
    }
}

void Wh_ModUninit() {
    if (!g_isStartHost) {
        wallpaper::StopPicker();
        sysstats::Stop();
        return;
    }
    g_qlStop = true;
    g_stop = true;
    lyrics::Stop();
    weatherw::Stop();
    mediaw::Stop();
    sysstats::Stop();
    cardhost::Stop();
    if (g_qlThread.joinable()) g_qlThread.join();
    if (g_thread.joinable()) g_thread.join();
    RestartStartMenu();
}
