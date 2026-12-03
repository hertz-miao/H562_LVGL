param(
    [string]$OutFile = "d:\STM32_Project\H562_LVGL\ui\ui_win_watermark.c",
    [string]$Symbol  = "img_win_watermark",
    [string]$Preview = "$env:TEMP\win_watermark_preview.png"
)

<#
.SYNOPSIS
    用 Windows 系统字体(微软雅黑)把「Windows 未激活」水印渲染成 LVGL 16bit 带透明通道的图像。

.DESCRIPTION
    为什么不直接搬整套中文字库:
      - 完整 CJK 字库(LVGL 8.2 的 SimSun 16 CJK)约 100~200KB, 微软雅黑全量更是数 MB;
      - 水印是"静态文字", 用系统字体在 PC 端渲染成一张小图(RGB565+Alpha)最划算,
        既能得到原汁原味的系统字体观感, 又只占几十 KB Flash.

.NOTES
    坑: Windows PowerShell 5.1 里对 byte 做 -shl/-shr 会按 byte 截断, 必须 [int] 转换!
#>

Add-Type -AssemblyName System.Drawing

$text1 = "激活 Windows"
$text2 = "转到设置以激活 Windows。"

# 系统字体: 微软雅黑 (Win10 自带)
$font1 = [System.Drawing.Font]::new("Microsoft YaHei", 13, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Point)
$font2 = [System.Drawing.Font]::new("Microsoft YaHei", 9,  [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Point)

# 先量尺寸
$probe = [System.Drawing.Bitmap]::new(1, 1)
$gp = [System.Drawing.Graphics]::FromImage($probe)
$m1 = $gp.MeasureString($text1, $font1)
$m2 = $gp.MeasureString($text2, $font2)
$gp.Dispose()
$probe.Dispose()

$w = [int][Math]::Ceiling([Math]::Max($m1.Width, $m2.Width)) + 8
$h = [int][Math]::Ceiling($m1.Height + $m2.Height) + 4

$bmp = [System.Drawing.Bitmap]::new($w, $h, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::Transparent)
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias

$sf = [System.Drawing.StringFormat]::new()
$sf.Alignment = [System.Drawing.StringAlignment]::Far
$sf.FormatFlags = 0

$shadow = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(120, 0, 0, 0))
$white  = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(235, 255, 255, 255))

# 第一行
$r1  = [System.Drawing.RectangleF]::new(4, 0, ($w - 8), ($m1.Height))
$r1s = [System.Drawing.RectangleF]::new(5, 1, ($w - 8), ($m1.Height))
$g.DrawString($text1, $font1, $shadow, $r1s, $sf)
$g.DrawString($text1, $font1, $white,  $r1,  $sf)

# 第二行
$r2  = [System.Drawing.RectangleF]::new(4, ($m1.Height - 2), ($w - 8), ($m2.Height))
$r2s = [System.Drawing.RectangleF]::new(5, ($m1.Height - 1), ($w - 8), ($m2.Height))
$g.DrawString($text2, $font2, $shadow, $r2s, $sf)
$g.DrawString($text2, $font2, $white,  $r2,  $sf)

$g.Dispose()
$bmp.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png)
Write-Host ("预览图: {0}  ({1} x {2})" -f $Preview, $w, $h)

# ---- 生成 LVGL C 文件 (TRUE_COLOR_ALPHA: RGB565 + A) ----
$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine("/*")
[void]$sb.AppendLine(" * @file " + [IO.Path]::GetFileName($OutFile))
[void]$sb.AppendLine(" * @brief Windows 未激活水印 (微软雅黑, 由 tools/gen_win_watermark.ps1 生成)")
[void]$sb.AppendLine(" *        格式: LV_IMG_CF_TRUE_COLOR_ALPHA (16bit RGB565 + Alpha)")
[void]$sb.AppendLine(" */")
[void]$sb.AppendLine('#include "lvgl.h"')
[void]$sb.AppendLine("")
[void]$sb.AppendLine("#ifndef LV_ATTRIBUTE_MEM_ALIGN")
[void]$sb.AppendLine("#define LV_ATTRIBUTE_MEM_ALIGN")
[void]$sb.AppendLine("#endif")
[void]$sb.AppendLine("")
[void]$sb.AppendLine("const LV_ATTRIBUTE_MEM_ALIGN uint8_t ${Symbol}_map[] = {")

$line = New-Object System.Text.StringBuilder
$cnt = 0
for ($y = 0; $y -lt $h; $y++) {
    for ($x = 0; $x -lt $w; $x++) {
        $c  = $bmp.GetPixel($x, $y)
        $r  = [int]$c.R
        $gg = [int]$c.G
        $b  = [int]$c.B
        $a  = [int]$c.A
        if ($a -eq 0) {
            $r = 0; $gg = 0; $b = 0
        }
        $v  = (($r -shr 3) -shl 11) -bor (($gg -shr 2) -shl 5) -bor ($b -shr 3)
        $lo = $v -band 0xFF
        $hi = ($v -shr 8) -band 0xFF
        [void]$line.Append(("0x{0:x2},0x{1:x2},0x{2:x2}," -f $lo, $hi, $a))
        $cnt++
        if (($cnt % 8) -eq 0) {
            [void]$sb.AppendLine("    " + $line.ToString())
            [void]$line.Clear()
        }
    }
}
if ($line.Length -gt 0) { [void]$sb.AppendLine("    " + $line.ToString()) }

[void]$sb.AppendLine("};")
[void]$sb.AppendLine("")
[void]$sb.AppendLine("const lv_img_dsc_t ${Symbol} = {")
[void]$sb.AppendLine("  .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,")
[void]$sb.AppendLine("  .header.always_zero = 0,")
[void]$sb.AppendLine("  .header.reserved = 0,")
[void]$sb.AppendLine("  .header.w = $w,")
[void]$sb.AppendLine("  .header.h = $h,")
[void]$sb.AppendLine("  .data_size = $($w * $h) * LV_IMG_PX_SIZE_ALPHA_BYTE,")
[void]$sb.AppendLine("  .data = ${Symbol}_map,")
[void]$sb.AppendLine("};")

[IO.File]::WriteAllText($OutFile, $sb.ToString(), (New-Object System.Text.UTF8Encoding $false))
Write-Host ("已生成: {0} ({1} 字节)" -f $OutFile, (Get-Item $OutFile).Length)

$bmp.Dispose()
$font1.Dispose()
$font2.Dispose()
