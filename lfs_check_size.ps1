$items = git lfs ls-files --size |
ForEach-Object {
    if ($_ -match "\(([\d\.]+)\s*(KB|MB|GB)\)") {
        $bytes = switch ($matches[2]) {
            "KB" { [double]$matches[1] * 1KB }
            "MB" { [double]$matches[1] * 1MB }
            "GB" { [double]$matches[1] * 1GB }
        }

        [PSCustomObject]@{
            Line  = $_
            Bytes = $bytes
        }
    }
}

# Sorted output
$items | Sort-Object Bytes -Descending | Select-Object Line

# Total sum
$sum = ($items | Measure-Object Bytes -Sum).Sum
"`nTOTAL: {0:N2} MB ({1:N2} GB)" -f ($sum / 1MB), ($sum / 1GB)
