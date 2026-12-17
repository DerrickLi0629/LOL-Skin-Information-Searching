# Generate the installer's original compass panel using Windows drawing primitives.
# The packaged PNG is included so normal builds do not run this tool.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$panel=[Bitmap]::new(656,1256)
$draw=[Graphics]::FromImage($panel)
$draw.SmoothingMode=[SmoothingMode]::AntiAlias
$draw.ScaleTransform(4,4)
$draw.TranslateTransform(82,157)
function Get-AtlasColor([string]$Hex,[int]$Alpha=255){
    [Color]::FromArgb($Alpha,[ColorTranslator]::FromHtml('#'+$Hex))
}
function Add-AtlasLine($Ink,$Opacity,$Weight,$X1,$Y1,$X2,$Y2){
    $pen=[Pen]::new((Get-AtlasColor $Ink $Opacity),[single]$Weight)
    $draw.DrawLine($pen,[single]$X1,[single]$Y1,[single]$X2,[single]$Y2)
    $pen.Dispose()
}
function Add-AtlasRing($Ink,$Opacity,$Weight,$Radius,$X=0,$Y=0){
    $pen=[Pen]::new((Get-AtlasColor $Ink $Opacity),[single]$Weight)
    $draw.DrawEllipse($pen,[single]($X-$Radius),[single]($Y-$Radius),[single]($Radius*2),[single]($Radius*2))
    $pen.Dispose()
}
function Add-AtlasFacet($Ink,$Opacity,[double[]]$Coordinates){
    $brush=[SolidBrush]::new((Get-AtlasColor $Ink $Opacity))
    $points=for($i=0;$i -lt $Coordinates.Length;$i+=2){[PointF]::new($Coordinates[$i],$Coordinates[$i+1])}
    $draw.FillPolygon($brush,[PointF[]]$points)
    $brush.Dispose()
}
function Add-AtlasStar($X,$Y,$Size,$Ink,$Opacity){
    $state=$draw.Save()
    $draw.TranslateTransform($X,$Y)
    $draw.ScaleTransform($Size,$Size)
    Add-AtlasFacet $Ink $Opacity @(0,-1.4,0.21,-0.22,1,0,0.21,0.22,0,1.4,-0.21,0.22,-1,0,-0.21,-0.22)
    $draw.Restore($state)
}
try {
    $back=[LinearGradientBrush]::new([PointF]::new(-82,-157),[PointF]::new(82,157),(Get-AtlasColor '122941'),(Get-AtlasColor '091322'))
    $draw.FillRectangle($back,-83,-158,166,316)
    $back.Dispose()
    $path=[GraphicsPath]::new()
    $path.AddEllipse(-150,-145,300,290)
    $glow=[PathGradientBrush]::new($path)
    $glow.CenterColor=Get-AtlasColor '1B6173' 178
    $glow.SurroundColors=@((Get-AtlasColor '1B6173' 0))
    $draw.FillPath($glow,$path)
    $glow.Dispose()
    $path.Dispose()
    $random=[Random]::new(2624)
    for($i=0;$i -lt 145;$i++){
        $x=$random.Next(-82,82)
        $y=$random.Next(-157,157)
        if($x*$x+$y*$y -gt 1700){
            Add-AtlasStar $x $y ($random.Next(2,10)/10) 'B4E6F6' ($random.Next(50,165))
        }
    }
    foreach($sign in @(-1,1)){
        Add-AtlasRing '70B9CB' 52 0.45 131 (68*$sign) (115*$sign)
        Add-AtlasRing '70B9CB' 25 0.5 135 (68*$sign) (115*$sign)
        Add-AtlasLine 'C6B78C' 125 0.48 0 (134*$sign) 0 (80*$sign)
        Add-AtlasStar 0 (139*$sign) 3 'FFD891' 220
        Add-AtlasStar 0 (75*$sign) 1.8 '82E1D7' 210
        Add-AtlasLine '99CEDC' 85 0.42 (73*$sign) 0 (65*$sign) 0
    }
    foreach($radius in @(46,57,64,90,106)){
        Add-AtlasRing '92C4D4' 72 0.4 $radius
    }
    for($i=0;$i -lt 120;$i++){
        $bold=$i%10 -eq 0
        $length=if($bold){4.0}else{1.4}
        $opacity=if($bold){185}else{85}
        Add-AtlasLine 'FFDFAB' $opacity 0.52 0 -62 0 (-62+$length)
        $draw.RotateTransform(3)
    }
    Add-AtlasRing 'E3B261' 224 1.25 40
    Add-AtlasRing 'FCE0A2' 154 0.48 36.75
    Add-AtlasLine '71B5BF' 123 0.45 -82 102 82 -102
    Add-AtlasStar -47 58 3.3 '91E6E3' 242
    Add-AtlasStar 52 -65 2.7 'FFEAC9' 245
    Add-AtlasStar 38 -42 5 'FFEAC9' 250
    Add-AtlasStar -59 -96 2 '9BEAE6' 245
    Add-AtlasStar 63 97 2.3 'FAD594' 230
    Add-AtlasFacet '112939' 255 @(0,-55,20,-17,53,0,20,17,0,55,-20,17,-53,0,-20,-17)
    Add-AtlasFacet 'C58A3A' 255 @(0,-51,15,-15,49,0,15,13,0,51,-15,13,-49,0,-15,-15)
    Add-AtlasFacet 'FFE8B0' 255 @(0,-51,0,0,-49,0,-15,-15)
    Add-AtlasFacet 'FFD075' 255 @(0,0,49,0,15,13,0,51)
    Add-AtlasFacet '14293B' 255 @(0,-29,17,0,0,29,-17,0)
    Add-AtlasFacet '72E1D4' 255 @(0,-18,9,0,0,18,-9,0)
    Add-AtlasFacet 'C0FFF0' 255 @(0,-18,0,0,-9,0)
    Add-AtlasFacet '32A99E' 255 @(0,0,9,0,0,18)
    $panel.Save((Join-Path $PSScriptRoot '..\installer\compass.png'),[Imaging.ImageFormat]::Png)
}finally{
    $draw.Dispose()
    $panel.Dispose()
}
