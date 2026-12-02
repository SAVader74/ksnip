# Downloads the files for the offline AI text reader (about 125 MB, one time):
#   - ONNX Runtime 1.20.1 from Microsoft (NuGet)   - PaddleOCR v4 models from the open-source RapidOCR project (Hugging Face)
# Run from the project folder:  powershell -ExecutionPolicy Bypass -File scripts\windows\fetch-ai-files.ps1
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$third = Join-Path $root 'third_party'
$ort = Join-Path $third 'ort_pkg'
$models = Join-Path $third 'models'
New-Item -ItemType Directory -Force $ort, $models | Out-Null

if (-not (Test-Path "$ort\runtimes\win-x64\native\onnxruntime.dll")) {
    $pkg = Join-Path $ort 'ort.nupkg'
    Invoke-WebRequest 'https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.20.1/microsoft.ml.onnxruntime.1.20.1.nupkg' -OutFile $pkg
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead($pkg)
    foreach ($e in $zip.Entries) {
        if ($e.FullName -like 'runtimes/win-x64/native/*' -or $e.FullName -like 'build/native/include/*') {
            $dest = Join-Path $ort $e.FullName
            if ($e.Name -eq '') { continue }
            New-Item -ItemType Directory -Force (Split-Path $dest) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $dest, $true)
        }
    }
    $zip.Dispose()
    Remove-Item $pkg
}

$base = 'https://huggingface.co/SWHL/RapidOCR/resolve/main/PP-OCRv4'
if (-not (Test-Path "$models\det.onnx")) { Invoke-WebRequest "$base/ch_PP-OCRv4_det_infer.onnx" -OutFile "$models\det.onnx" }
if (-not (Test-Path "$models\rec.onnx")) { Invoke-WebRequest "$base/ch_PP-OCRv4_rec_infer.onnx" -OutFile "$models\rec.onnx" }

# The character list is stored inside the recognition model, write it out as keys.txt
$bytes = [IO.File]::ReadAllBytes("$models\rec.onnx")
$marker = [byte[]](@(0x0A, 0x09) + [Text.Encoding]::ASCII.GetBytes("character") + @(0x12))
$pos = -1
for ($i = 0; $i -lt $bytes.Length - $marker.Length; $i++) {
    $ok = $true
    for ($j = 0; $j -lt $marker.Length; $j++) { if ($bytes[$i + $j] -ne $marker[$j]) { $ok = $false; break } }
    if ($ok) { $pos = $i + $marker.Length; break }
}
if ($pos -lt 0) { throw 'Character list not found in the recognition model.' }
$len = 0; $shift = 0
while ($true) { $b = $bytes[$pos]; $pos++; $len = $len -bor (($b -band 0x7f) -shl $shift); $shift += 7; if ($b -lt 0x80) { break } }
$text = [Text.Encoding]::UTF8.GetString($bytes, $pos, $len)
[IO.File]::WriteAllText("$models\keys.txt", $text, (New-Object Text.UTF8Encoding($false)))
Write-Host 'AI files ready in third_party\. Rebuild ksnip to include the AI text reader.'
