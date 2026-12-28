# make_icon.ps1 <out.ico>: draws the program icon (own artwork, nothing from the game): a compact disc in a crosshair on a purple plate.
param([Parameter(Mandatory)][string]$Out)
Add-Type -AssemblyName System.Drawing
function Get-IconImage([int]$n) {
  $b = New-Object Drawing.Bitmap $n, $n; $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $k = $n / 256.0; $g.ScaleTransform($k, $k)
  $path = New-Object Drawing.Drawing2D.GraphicsPath
  $path.AddArc(4, 4, 84, 84, 180, 90); $path.AddArc(168, 4, 84, 84, 270, 90); $path.AddArc(168, 168, 84, 84, 0, 90); $path.AddArc(4, 168, 84, 84, 90, 90); $path.CloseFigure()
  $rect = New-Object Drawing.Rectangle 0, 0, 256, 256
  $plate = New-Object Drawing.Drawing2D.LinearGradientBrush $rect, ([Drawing.Color]::FromArgb(92, 34, 132)), ([Drawing.Color]::FromArgb(22, 10, 38)), 60.0
  $g.FillPath($plate, $path)
  $g.FillEllipse((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(214, 218, 230))), 50, 50, 156, 156)
  $colors = @(255, 96, 96), @(255, 206, 84), @(110, 226, 140), @(96, 170, 255), @(196, 120, 255); $i = 0
  foreach ($c in $colors) { $br = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(150, $c[0], $c[1], $c[2])); $g.FillPie($br, 54, 54, 148, 148, -70 + $i * 15, 15); $g.FillPie($br, 54, 54, 148, 148, 110 + $i * 15, 15); $i++ }
  $g.FillEllipse((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(236, 238, 246))), 98, 98, 60, 60)
  $g.FillEllipse((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(36, 14, 54))), 114, 114, 28, 28)
  $w = if ($n -lt 40) { 20 } else { 11 }; $pen = New-Object Drawing.Pen ([Drawing.Color]::White), $w; $pen.StartCap = 'Round'; $pen.EndCap = 'Round'
  $g.DrawLine($pen, 128, 18, 128, 72); $g.DrawLine($pen, 128, 184, 128, 238); $g.DrawLine($pen, 18, 128, 72, 128); $g.DrawLine($pen, 184, 128, 238, 128)
  if ($n -ge 40) { $ring = New-Object Drawing.Pen ([Drawing.Color]::White), 7; $g.DrawEllipse($ring, 38, 38, 180, 180) }
  $g.Dispose(); $m = New-Object IO.MemoryStream; $b.Save($m, [Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); , $m.ToArray()
}
$sizes = 16, 20, 24, 32, 40, 48, 64, 128, 256; $img = New-Object Collections.ArrayList; foreach ($n in $sizes) { [void]$img.Add((Get-IconImage $n)) }
$m = New-Object IO.MemoryStream; $w = New-Object IO.BinaryWriter $m; $w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count); $at = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) { $s = [byte]($sizes[$i] % 256); $w.Write($s); $w.Write($s); $w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$img[$i].Length); $w.Write([uint32]$at); $at += $img[$i].Length }
foreach ($x in $img) { $w.Write([byte[]]$x) }
[IO.File]::WriteAllBytes($Out, $m.ToArray())
