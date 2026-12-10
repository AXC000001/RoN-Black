# Dibuja la portada del mod (media\portada.png). Sin recursos del juego.
# Mismos colores y letra que RoN Black Recoil; el emblema es propio de RoN Black:
# un escudo con tres galones, el equipo que avanza, el de arriba en rojo.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
New-Item -ItemType Directory -Force "$T\media" | Out-Null

$W, $H = 1920, 1080
$bmp = [Drawing.Bitmap]::new($W, $H)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'
$g.TextRenderingHint = 'AntiAliasGridFit'

function Color($hex, $alfa = 255) {
    $c = [Drawing.ColorTranslator]::FromHtml($hex)
    [Drawing.Color]::FromArgb($alfa, $c.R, $c.G, $c.B)
}
function Pincel($hex, $alfa = 255) { [Drawing.SolidBrush]::new((Color $hex $alfa)) }
function Pluma($hex, $grosor, $alfa = 255) {
    $p = [Drawing.Pen]::new((Color $hex $alfa), $grosor)
    $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p.LineJoin = 'Round'
    $p
}

# Fondo: liso, con una luz suave detrás del emblema
$g.Clear((Color '#0b0d10'))
$cx, $cy = 1400, 540
$luz = [Drawing.Drawing2D.GraphicsPath]::new()
$luz.AddEllipse($cx - 700, $cy - 700, 1400, 1400)
$brillo = [Drawing.Drawing2D.PathGradientBrush]::new($luz)
$brillo.CenterColor = Color '#1a2027'
$brillo.SurroundColors = [Drawing.Color[]]@((Color '#0b0d10' 0))
$g.FillPath($brillo, $luz)

# Escudo: hombros rectos y punta abajo
function Escudo($ancho, $alto) {
    $m = $ancho / 2; $arriba = $cy - $alto / 2; $hombro = $arriba + $alto * 0.52; $punta = $cy + $alto / 2
    $p = [Drawing.Drawing2D.GraphicsPath]::new()
    $p.AddLine([single]($cx - $m), [single]$arriba, [single]($cx + $m), [single]$arriba)
    $p.AddLine([single]($cx + $m), [single]$arriba, [single]($cx + $m), [single]$hombro)
    $p.AddBezier([single]($cx + $m), [single]$hombro, [single]($cx + $m), [single]($hombro + $alto * 0.28),
        [single]($cx + $m * 0.45), [single]($punta - $alto * 0.08), [single]$cx, [single]$punta)
    $p.AddBezier([single]$cx, [single]$punta, [single]($cx - $m * 0.45), [single]($punta - $alto * 0.08),
        [single]($cx - $m), [single]($hombro + $alto * 0.28), [single]($cx - $m), [single]$hombro)
    $p.CloseFigure()
    $p
}
$g.FillPath((Pincel '#14181d' 230), (Escudo 400 480))
$g.DrawPath((Pluma '#e8eaed' 6 215), (Escudo 400 480))
$g.DrawPath((Pluma '#ff8a2a' 2 80), (Escudo 352 432))

# Tres galones: el equipo en fila; el de cabeza en rojo
function Galon($y, $hex, $alfa) {
    $ala = 106; $caida = 64
    $pts = [Drawing.PointF[]]@(
        [Drawing.PointF]::new($cx - $ala, $y + $caida),
        [Drawing.PointF]::new($cx, $y),
        [Drawing.PointF]::new($cx + $ala, $y + $caida))
    $g.DrawLines((Pluma $hex 26 $alfa), $pts)
}
Galon ($cy - 125) '#ff3b30' 255
Galon ($cy - 35) '#e8eaed' 220
Galon ($cy + 55) '#e8eaed' 120

# Texto
function Texto($texto, $tam, $hex, $x, $y, $estilo = 'Bold', $fuente = 'Bahnschrift') {
    $f = [Drawing.Font]::new($fuente, [single]$tam, [Drawing.FontStyle]$estilo, [Drawing.GraphicsUnit]::Pixel)
    $g.DrawString($texto, $f, (Pincel $hex), [single]$x, [single]$y, [Drawing.StringFormat]::GenericTypographic)
}
Texto 'READY OR NOT  ·  MOD' 34 '#8a929c' 150 288 'Regular'
Texto 'RoN' 150 '#f2f3f5' 142 345
Texto 'BLACK' 232 '#ff3b30' 138 495
$g.FillRectangle((Pincel '#ff8a2a'), 148, 745, 120, 6)
Texto 'Smarter enemies. A team you can trust.' 40 '#b9c0c8' 148 778 'Regular'

$salida = "$T\media\portada.png"
$bmp.Save($salida, [Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
"{0}: {1:N0} bytes" -f $salida, (Get-Item $salida).Length
