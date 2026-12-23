# Original spring cube artwork for the game and setup icons.
Add-Type -AssemblyName System.Drawing
$bitmap = [Drawing.Bitmap]::new(128,128)
$g = [Drawing.Graphics]::FromImage($bitmap)
$g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.Clear([Drawing.Color]::Transparent)
function Paint-Facet ($Color, [int[]] $XY) {
    $brush = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Color))
    $points = for ($i=0; $i -lt $XY.Length; $i+=2) { [Drawing.Point]::new($XY[$i],$XY[$i+1]) }
    $g.FillPolygon($brush,[Drawing.Point[]]$points)
    $brush.Dispose()
}
Paint-Facet '#102331' @(64,1,124,31,124,96,64,127,4,96,4,31)
Paint-Facet '#dfffa2' @(64,8,115,33,64,58,13,33)
Paint-Facet '#35ceae' @(10,39,61,64,61,118,10,93)
Paint-Facet '#247591' @(118,39,67,64,67,118,118,93)
Paint-Facet '#ffffff' @(37,61,40,75,51,81,40,82,37,94,33,80,22,74,33,73)
$g.Dispose()
$png = [IO.MemoryStream]::new()
$bitmap.Save($png,[Drawing.Imaging.ImageFormat]::Png)
[IO.File]::WriteAllBytes((Join-Path $PSScriptRoot '../build/spring.png'),$png.ToArray())
$bitmap.Dispose()
$out = [IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PSScriptRoot '../build/spring.ico')))
try {
    $out.Write([byte[]]@(0,0,1,0,1,0,128,128,0,0,1,0,32,0))
    $out.Write([int]$png.Length)
    $out.Write([int]22)
    $out.Write($png.ToArray())
} finally { $out.Dispose(); $png.Dispose() }
