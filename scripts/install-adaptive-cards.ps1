# Install the Adaptive Cards libraries for Start Menu Widgets. Disable the mod first.
& {
    $installAdaptiveCards = {
        $ErrorActionPreference = 'Stop'

        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $folder = Join-Path $env:ProgramData 'AdaptiveCards'
        New-Item -ItemType Directory -Path $folder -Force | Out-Null

        $packages = [ordered]@{}

        foreach ($name in @('AdaptiveCards.ObjectModel.Uwp', 'AdaptiveCards.Rendering.Uwp')) {
            $id = $name.ToLowerInvariant()
            $index = Invoke-RestMethod -Uri "https://api.nuget.org/v3-flatcontainer/$id/index.json"

            $version = $index.versions |
                Where-Object { $_ -notmatch '-' } |
                Sort-Object { [version]$_ } -Descending |
                Select-Object -First 1

            if (-not $version) {
                throw "No stable NuGet version found for $name."
            }

            $packages[$name] = $version
        }

        foreach ($package in $packages.GetEnumerator()) {
            $name = $package.Key
            $id = $name.ToLowerInvariant()
            $version = $package.Value
            $url = "https://api.nuget.org/v3-flatcontainer/$id/$version/$id.$version.nupkg"
            $zip = Join-Path $folder "$([guid]::NewGuid()).zip"

            $target = Join-Path $folder $name
            Write-Host "Installing $name $version..."
            try {
                Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zip
                Expand-Archive -LiteralPath $zip -DestinationPath $target -Force
                $dll = Join-Path $target "runtimes\win10-x64\native\$name.dll"
                if (-not (Test-Path -LiteralPath $dll -PathType Leaf)) {
                    throw "Missing x64 library after extraction: $dll"
                }
            } finally {
                if (Test-Path -LiteralPath $zip) {
                    Remove-Item -LiteralPath $zip
                }
            }
        }

        Write-Host "Adaptive Cards installed in $folder"
    }

    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = [Security.Principal.WindowsPrincipal]::new($identity)

    if ($principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        & $installAdaptiveCards
    } else {
        $encoded = [Convert]::ToBase64String(
            [Text.Encoding]::Unicode.GetBytes($installAdaptiveCards.ToString())
        )
        Start-Process -FilePath "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" `
            -Verb RunAs -ArgumentList '-NoProfile', '-NoExit', '-EncodedCommand', $encoded
    }
}
