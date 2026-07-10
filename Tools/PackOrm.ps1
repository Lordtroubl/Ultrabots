param(
    [string]$ProjectRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class OrmPacker
{
    private static byte[] ReadPixels(Bitmap source, int width, int height)
    {
        using (var converted = new Bitmap(width, height, PixelFormat.Format32bppArgb))
        {
            using (Graphics graphics = Graphics.FromImage(converted))
            {
                graphics.DrawImage(source, 0, 0, width, height);
            }
            var rect = new Rectangle(0, 0, width, height);
            var data = converted.LockBits(rect, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            try
            {
                byte[] pixels = new byte[Math.Abs(data.Stride) * height];
                Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
                return pixels;
            }
            finally { converted.UnlockBits(data); }
        }
    }

    public static void Pack(string aoPath, string roughnessPath, string metallicPath, string outputPath)
    {
        using (var roughness = new Bitmap(roughnessPath))
        using (var metallic = new Bitmap(metallicPath))
        using (var ao = String.IsNullOrWhiteSpace(aoPath) ? null : new Bitmap(aoPath))
        {
            int width = roughness.Width;
            int height = roughness.Height;
            if (metallic.Width != width || metallic.Height != height ||
                (ao != null && (ao.Width != width || ao.Height != height)))
                throw new InvalidOperationException("ORM source dimensions must match.");

            byte[] roughnessPixels = ReadPixels(roughness, width, height);
            byte[] metallicPixels = ReadPixels(metallic, width, height);
            byte[] aoPixels = ao == null ? null : ReadPixels(ao, width, height);
            using (var output = new Bitmap(width, height, PixelFormat.Format32bppArgb))
            {
                var rect = new Rectangle(0, 0, width, height);
                var outputData = output.LockBits(rect, ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
                try
                {
                    int byteCount = Math.Abs(outputData.Stride) * height;
                    byte[] packed = new byte[byteCount];
                    for (int index = 0; index < byteCount; index += 4)
                    {
                        packed[index + 0] = metallicPixels[index + 2]; // B: metallic
                        packed[index + 1] = roughnessPixels[index + 2]; // G: roughness
                        packed[index + 2] = aoPixels == null ? (byte)255 : aoPixels[index + 2]; // R: AO
                        packed[index + 3] = 255;
                    }
                    Marshal.Copy(packed, 0, outputData.Scan0, packed.Length);
                }
                finally { output.UnlockBits(outputData); }
                output.Save(outputPath, ImageFormat.Png);
            }
        }
    }
}
'@

$metalFloor = Join-Path $ProjectRoot 'SourceAssets\Textures\MetallicFloor'
$powder = Join-Path $ProjectRoot 'SourceAssets\Textures\PowderCoating\PBR_Materials'
$output = Join-Path $ProjectRoot 'SourceAssets\Processed'
New-Item -ItemType Directory -Force -Path $output | Out-Null

[OrmPacker]::Pack(
    (Join-Path $metalFloor 'Metallic_Floor_AO.png'),
    (Join-Path $metalFloor 'Metallic_Floor_R.png'),
    (Join-Path $metalFloor 'Metallic_Floor_M.png'),
    (Join-Path $output 'Metallic_Floor_ORM.png'))

foreach ($id in '101', '201', '301')
{
    $source = Join-Path $powder "PC-ADV-$id\2K BITMAPS"
    [OrmPacker]::Pack(
        $null,
        (Join-Path $source "Roughness_PC_ADV_$id.png"),
        (Join-Path $source "Metallic_PC_ADV_$id.png"),
        (Join-Path $output "PC_ADV_${id}_ORM.png"))
}

Get-ChildItem -LiteralPath $output -Filter '*_ORM.png' | Select-Object Name, Length
