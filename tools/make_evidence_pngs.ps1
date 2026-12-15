Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot

$items = @(
    @("screenshots/build/build_environment.txt", "screenshots/build/build_environment.png", "BUILD ENVIRONMENT"),
    @("screenshots/driver/source_inventory.txt", "screenshots/driver/source_inventory.png", "SOURCE INVENTORY"),
    @("screenshots/driver/abi_implementation.txt", "screenshots/driver/abi_implementation.png", "DRIVER ABI IMPLEMENTATION"),
    @("screenshots/userspace/test_binaries.txt", "screenshots/userspace/test_binaries.png", "USERSPACE TEST BUILD"),
    @("screenshots/qemu/README.md", "screenshots/qemu/qemu_validation.png", "QEMU VALIDATION"),
    @("screenshots/final-validation.txt", "screenshots/final/final_validation.png", "FINAL RELEASE VALIDATION")
)

$bodyFont = New-Object System.Drawing.Font("Consolas", 15)
$titleFont = New-Object System.Drawing.Font("Segoe UI", 22, [System.Drawing.FontStyle]::Bold)
$smallFont = New-Object System.Drawing.Font("Segoe UI", 11)

foreach ($item in $items) {

    $inputPath = Join-Path $root $item[0]
    $outputPath = Join-Path $root $item[1]
    $title = $item[2]

    $lines = @(Get-Content -LiteralPath $inputPath)

    $width = 1800
    $lineHeight = 27
    $height = [Math]::Max(500, 150 + (($lines.Count + 2) * $lineHeight))

    $bitmap = New-Object System.Drawing.Bitmap($width, $height)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)

    $graphics.Clear([System.Drawing.Color]::FromArgb(18,18,18))

    $graphics.DrawString(
        $title,
        $titleFont,
        [System.Drawing.Brushes]::White,
        35,
        25
    )

    $graphics.DrawString(
        "Virtual Industrial Sensor Controller | Release Evidence",
        $smallFont,
        [System.Drawing.Brushes]::LightGray,
        38,
        68
    )

    $y = 105

    foreach ($line in $lines) {
        $graphics.DrawString(
            $line,
            $bodyFont,
            [System.Drawing.Brushes]::Gainsboro,
            35,
            $y
        )
        $y += $lineHeight
    }

    $graphics.DrawRectangle(
        [System.Drawing.Pens]::Gray,
        10,
        10,
        ($width - 20),
        ($height - 20)
    )

    $bitmap.Save(
        $outputPath,
        [System.Drawing.Imaging.ImageFormat]::Png
    )

    $graphics.Dispose()
    $bitmap.Dispose()

    Write-Host "CREATED: $($item[1])"
}
