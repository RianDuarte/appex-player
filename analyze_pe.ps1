param([string]$Path)

$data = [System.IO.File]::ReadAllBytes($Path)
Write-Host ("File size: " + $data.Length + " bytes")

$peOffset = [System.BitConverter]::ToUInt32($data, 0x3C)
Write-Host ("PE header at: 0x" + $peOffset.ToString("X8"))

if ($data[$peOffset] -eq 0x50 -and $data[$peOffset+1] -eq 0x45) {
    $numSections = [System.BitConverter]::ToUInt16($data, ($peOffset + 6))
    Write-Host ("Number of sections: " + $numSections)
    $optHeaderSize = [System.BitConverter]::ToUInt16($data, ($peOffset + 20))
    $sectionOffset = $peOffset + 24 + $optHeaderSize
    Write-Host ("Section headers at: 0x" + $sectionOffset.ToString("X8"))
    
    for ($i = 0; $i -lt $numSections; $i++) {
        $secStart = $sectionOffset + $i * 40
        $nameBytes = $data[$secStart..($secStart+7)]
        $name = [System.Text.Encoding]::ASCII.GetString($nameBytes)
        $virtualSize = [System.BitConverter]::ToUInt32($data, ($secStart + 8))
        $virtualAddr = [System.BitConverter]::ToUInt32($data, ($secStart + 12))
        $rawSize = [System.BitConverter]::ToUInt32($data, ($secStart + 16))
        $rawAddr = [System.BitConverter]::ToUInt32($data, ($secStart + 20))
        Write-Host ("  " + $name + ": VA=0x" + $virtualAddr.ToString("X8") + " VS=0x" + $virtualSize.ToString("X") + " RAW=0x" + $rawAddr.ToString("X8") + " RS=0x" + $rawSize.ToString("X"))
    }
}
