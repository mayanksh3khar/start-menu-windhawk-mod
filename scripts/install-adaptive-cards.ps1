# For the x64 Start Menu Widgets mod. Disable the mod before installation.
& {
    $ErrorActionPreference = 'Stop'
    $install = {
        $ErrorActionPreference = 'Stop'
        if (-not [Environment]::Is64BitProcess) {
            throw 'Use 64-bit PowerShell to install the x64 libraries.'
        }
        $parent = [Environment]::GetFolderPath([Environment+SpecialFolder]::ProgramFiles)
        if (-not $parent) { throw 'Program Files is unavailable.' }
        $folder = Join-Path $parent 'StartMenuWidgets.AdaptiveCards'
        if (Test-Path -LiteralPath $folder) {
            throw "Refusing to overwrite an existing folder. Disable the mod and review $folder before reinstalling."
        }

        # Keep the versions and x64 DLL hashes in sync with the mod.
        $packages = @(
            @{ Name = 'AdaptiveCards.ObjectModel.Uwp'; Version = '1.2.3'
               Hash = 'EA6BCDA30FD38ED2CC0D99FEE96E88CD468FDC53800BE0B6E63100F361951DBE' }
            @{ Name = 'AdaptiveCards.Rendering.Uwp'; Version = '3.2.9'
               Hash = 'BEEFE86EB94DEBEBF0DFC216C27AD8BEE48A1DDC10CB50CC204707EDDF802C45' }
        )
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $admin = [Security.Principal.SecurityIdentifier]::new('S-1-5-32-544')
        $acl = [Security.AccessControl.DirectorySecurity]::new()
        # Only SYSTEM and Administrators can write. Users and packaged apps can read and execute.
        $acl.SetSecurityDescriptorSddlForm('O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;0x1200a9;;;BU)(A;OICI;0x1200a9;;;AC)')
        $stage = Join-Path $parent ("StartMenuWidgets-" + [guid]::NewGuid().ToString('N'))
        $tls = [Net.ServicePointManager]::SecurityProtocol
        $created = $false
        try {
            [Net.ServicePointManager]::SecurityProtocol = $tls -bor [Net.SecurityProtocolType]::Tls12
            New-Item -ItemType Directory -Path $stage -ErrorAction Stop | Out-Null
            $created = $true
            Set-Acl -LiteralPath $stage -AclObject $acl
            foreach ($pkg in $packages) {
                $name = $pkg.Name
                $id = $name.ToLowerInvariant()
                $version = $pkg.Version
                $url = "https://api.nuget.org/v3-flatcontainer/$id/$version/$id.$version.nupkg"
                $zip = Join-Path $stage 'package.zip'
                $dll = Join-Path $stage "$name.dll"
                Write-Host "Downloading $name $version..."
                Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zip
                $archive = [IO.Compression.ZipFile]::OpenRead($zip)
                try {
                    $entry = $archive.GetEntry("runtimes/win10-x64/native/$name.dll")
                    if (-not $entry) { $entry = $archive.GetEntry("runtimes\win10-x64\native\$name.dll") }
                    if (-not $entry -or $entry.Length -gt 8MB) { throw "Unexpected package contents for $name." }
                    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $dll, $false)
                } finally {
                    $archive.Dispose()
                }
                Remove-Item -LiteralPath $zip
                if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $pkg.Hash) {
                    throw "SHA-256 mismatch for $name. Installation cancelled."
                }
                $signature = Get-AuthenticodeSignature -LiteralPath $dll
                if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch '(^|, )O=Microsoft Corporation(,|$)') {
                    throw "Could not verify the Microsoft signature on $name."
                }
                $fileAcl = Get-Acl -LiteralPath $dll
                $fileAcl.SetOwner($admin)
                Set-Acl -LiteralPath $dll -AclObject $fileAcl
            }
            # Publish only the verified pair. Never merge into a pre-existing directory.
            [IO.Directory]::Move($stage, $folder)
            $created = $false
            Write-Host "Adaptive Cards installed in $folder"
        } finally {
            [Net.ServicePointManager]::SecurityProtocol = $tls
            if ($created) {
                foreach ($file in @('package.zip', 'AdaptiveCards.ObjectModel.Uwp.dll', 'AdaptiveCards.Rendering.Uwp.dll')) {
                    $path = Join-Path $stage $file
                    if (Test-Path -LiteralPath $path -PathType Leaf) { Remove-Item -LiteralPath $path }
                }
                [IO.Directory]::Delete($stage, $false)
            }
        }
    }

    $principal = [Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())
    if ($principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        & $install
    } else {
        $encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($install.ToString()))
        $exe = Join-Path ([Environment]::SystemDirectory) 'WindowsPowerShell\v1.0\powershell.exe'
        Start-Process -FilePath $exe -Verb RunAs -ArgumentList '-NoProfile', '-NoExit', '-EncodedCommand', $encoded
    }
}
