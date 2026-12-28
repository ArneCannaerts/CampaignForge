param(
    [Parameter(Mandatory)] [string]$Dir,   # folder with the rendered panel PNGs
    [Parameter(Mandatory)] [string]$Out    # path of the combined PNG
)
# Stitches the rendered diagram panels into one PNG, row by row.
# Called by render_diagram.js; the panel names must match its PANELS list.
Add-Type -AssemblyName System.Drawing

$rows = @(
    @('p5_characters', 'p6_items'),
    @('p8_places', 'p9_biomes'),
    @('p2_campaign', 'p4_mechanics', 'p7_combat'),
    @('p10_menu', 'p12_widgets'),
    @('p11_play', 'p3_enums', 'p1_legend')
)
$gap = 60          # space between panels
$margin = 60       # outer margin
$titleHeight = 90

$images = @{}
foreach ($row in $rows) {
    foreach ($name in $row) { $images[$name] = [System.Drawing.Image]::FromFile((Join-Path $Dir "$name.png")) }
}

$rowSizes = foreach ($row in $rows) {
    $w = ($row | ForEach-Object { $images[$_].Width } | Measure-Object -Sum).Sum + $gap * ($row.Count - 1)
    $h = ($row | ForEach-Object { $images[$_].Height } | Measure-Object -Maximum).Maximum
    [pscustomobject]@{ Width = $w; Height = $h }
}
$width  = [int](($rowSizes | Measure-Object -Property Width -Maximum).Maximum + 2 * $margin)
$height = [int](($rowSizes | Measure-Object -Property Height -Sum).Sum + $gap * ($rows.Count - 1) + 2 * $margin + $titleHeight)

$canvas = [System.Drawing.Bitmap]::new($width, $height)
$g = [System.Drawing.Graphics]::FromImage($canvas)
$g.Clear([System.Drawing.Color]::White)
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias

$font = New-Object System.Drawing.Font 'Segoe UI', 30, ([System.Drawing.FontStyle]::Bold)
$g.DrawString('CampaignForge - class model', $font, [System.Drawing.Brushes]::Black, $margin, $margin - 20)
$small = New-Object System.Drawing.Font 'Segoe UI', 14
$g.DrawString('One panel per area of the design. Empty boxes are classes drawn in full in another panel.', $small, [System.Drawing.Brushes]::DimGray, $margin + 4, $margin + 32)

$border = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(200, 200, 200)), 2
$y = $margin + $titleHeight
for ($r = 0; $r -lt $rows.Count; $r++) {
    $x = $margin
    foreach ($name in $rows[$r]) {
        $img = $images[$name]
        $g.DrawImage($img, $x, $y, $img.Width, $img.Height)
        $g.DrawRectangle($border, $x - 15, $y - 15, $img.Width + 30, $img.Height + 30)
        $x += $img.Width + $gap
    }
    $y += $rowSizes[$r].Height + $gap
}

$canvas.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $canvas.Dispose(); $images.Values | ForEach-Object { $_.Dispose() }
"saved $Out ($width x $height)"
