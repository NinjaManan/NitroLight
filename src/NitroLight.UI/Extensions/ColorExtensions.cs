namespace NitroLight.UI.Models;

using Windows.UI;

/// <summary>
/// Extension methods for color conversion
/// </summary>
public static class ColorExtensions
{
    public static Color ToWindowsColor(this ColorRGB rgb)
    {
        return Color.FromArgb(255, rgb.R, rgb.G, rgb.B);
    }

    public static ColorRGB ToColorRGB(this Color color)
    {
        return new ColorRGB(color.R, color.G, color.B);
    }
}