namespace NitroLight.UI.Models;

using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Runtime.CompilerServices;
using Windows.UI;

/// <summary>
/// RGB color model with helper methods
/// </summary>
public readonly struct ColorRGB : IEquatable<ColorRGB>
{
    public readonly byte R;
    public readonly byte G;
    public readonly byte B;

    public ColorRGB(byte r, byte g, byte b)
    {
        R = r;
        G = g;
        B = b;
    }

    public ColorRGB(uint color)
    {
        R = (byte)(color >> 16);
        G = (byte)(color >> 8);
        B = (byte)color;
    }

    public static ColorRGB FromArgb(uint argb)
    {
        return new ColorRGB((byte)(argb >> 16), (byte)(argb >> 8), (byte)argb);
    }

    public static ColorRGB FromHsv(float h, float s, float v)
    {
        h = Math.Clamp(h, 0, 360);
        s = Math.Clamp(s, 0, 1);
        v = Math.Clamp(v, 0, 1);

        if (s <= 0)
        {
            byte val = (byte)(v * 255);
            return new ColorRGB(val, val, val);
        }

        h /= 60;
        int i = (int)Math.Floor(h);
        float f = h - i;
        float p = v * (1 - s);
        float q = v * (1 - s * f);
        float t = v * (1 - s * (1 - f));

        float r, g, b;
        switch (i % 6)
        {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            default: r = v; g = p; b = q; break;
        }

        return new ColorRGB(
            (byte)Math.Clamp(r * 255, 0, 255),
            (byte)Math.Clamp(g * 255, 0, 255),
            (byte)Math.Clamp(b * 255, 0, 255));
    }

    public (float H, float S, float V) ToHsv()
    {
        float r = R / 255f;
        float g = G / 255f;
        float b = B / 255f;

        float max = Math.Max(r, Math.Max(g, b));
        float min = Math.Min(r, Math.Min(g, b));
        float delta = max - min;

        float h = 0, s = 0, v = max;

        if (delta > 0.001f)
        {
            s = delta / max;
            if (max == r) h = 60 * ((g - b) / delta % 6);
            else if (max == g) h = 60 * ((b - r) / delta + 2);
            else h = 60 * ((r - g) / delta + 4);
            if (h < 0) h += 360;
        }

        return (h, s, v);
    }

    public uint ToArgb() => (uint)((R << 16) | (G << 8) | B);

    public Color ToWindowsColor() => Color.FromArgb(255, R, G, B);

    public static ColorRGB Lerp(ColorRGB a, ColorRGB b, float t)
    {
        t = Math.Clamp(t, 0, 1);
        return new ColorRGB(
            (byte)(a.R + (b.R - a.R) * t),
            (byte)(a.G + (b.G - a.G) * t),
            (byte)(a.B + (b.B - a.B) * t));
    }

    public static ColorRGB LerpHsv(ColorRGB a, ColorRGB b, float t)
    {
        var (h1, s1, v1) = a.ToHsv();
        var (h2, s2, v2) = b.ToHsv();

        float dh = h2 - h1;
        if (dh > 180) dh -= 360;
        if (dh < -180) dh += 360;

        float h = h1 + dh * t;
        float s = s1 + (s2 - s1) * t;
        float v = v1 + (v2 - v1) * t;

        return FromHsv(h, s, v);
    }

    public float Luminance => 0.2126f * R / 255f + 0.7152f * G / 255f + 0.0722f * B / 255f;

    public float Saturation => ToHsv().S;

    public bool IsNearGrayscale(float threshold = 0.05f) => Saturation < threshold;

    public bool Equals(ColorRGB other) => R == other.R && G == other.G && B == other.B;
    public override bool Equals(object? obj) => obj is ColorRGB other && Equals(other);
    public override int GetHashCode() => HashCode.Combine(R, G, B);
    public static bool operator ==(ColorRGB a, ColorRGB b) => a.Equals(b);
    public static bool operator !=(ColorRGB a, ColorRGB b) => !a.Equals(b);
    public override string ToString() => $"#{R:X2}{G:X2}{B:X2}";
}

/// <summary>
/// HSV color model
/// </summary>
public readonly struct ColorHSV
{
    public readonly float H; // 0-360
    public readonly float S; // 0-1
    public readonly float V; // 0-1

    public ColorHSV(float h, float s, float v)
    {
        H = Math.Clamp(h, 0, 360);
        S = Math.Clamp(s, 0, 1);
        V = Math.Clamp(v, 0, 1);
    }

    public static ColorHSV FromRgb(ColorRGB rgb) => new(rgb.ToHsv().H, rgb.ToHsv().S, rgb.ToHsv().V);
    public ColorRGB ToRgb() => ColorRGB.FromHsv(H, S, V);
}

/// <summary>
/// CIELAB color model for perceptual color operations
/// </summary>
public readonly struct ColorLab
{
    public readonly float L; // 0-100
    public readonly float A; // -128 to 127
    public readonly float B; // -128 to 127

    public ColorLab(float l, float a, float b)
    {
        L = l; A = a; B = b;
    }

    public static ColorLab FromRgb(ColorRGB rgb)
    {
        // sRGB to linear RGB
        float ToLinear(float c)
        {
            c /= 255f;
            return c <= 0.04045f ? c / 12.92f : MathF.Pow((c + 0.055f) / 1.055f, 2.4f);
        }

        float r = ToLinear(rgb.R);
        float g = ToLinear(rgb.G);
        float b = ToLinear(rgb.B);

        // Linear RGB to XYZ (D65)
        float x = r * 0.4124564f + g * 0.3575761f + b * 0.1804375f;
        float y = r * 0.2126729f + g * 0.7151522f + b * 0.0721750f;
        float z = r * 0.0193339f + g * 0.1191920f + b * 0.9503041f;

        // XYZ to Lab (D65 reference white)
        float Fx = F(x / 0.95047f);
        float Fy = F(y / 1.0f);
        float Fz = F(z / 1.08883f);

        return new ColorLab(
            116f * Fy - 16f,
            500f * (Fx - Fy),
            200f * (Fy - Fz));
    }

    private static float F(float t)
    {
        const float delta = 6f / 29f;
        float t3 = t * t * t;
        return t3 > delta * delta * delta ? MathF.Cbrt(t3) : t / (3f * delta * delta) + 4f / 29f;
    }

    public ColorRGB ToRgb()
    {
        float fy = (L + 16f) / 116f;
        float fx = A / 500f + fy;
        float fz = fy - B / 200f;

        float Finv(float t)
        {
            const float delta = 6f / 29f;
            float t3 = t * t * t;
            return t3 > delta * delta * delta ? t3 : 3f * delta * delta * (t - 4f / 29f);
        }

        float x = 0.95047f * Finv(fx);
        float y = 1.0f * Finv(fy);
        float z = 1.08883f * Finv(fz);

        // XYZ to linear RGB
        float r = x * 3.2404542f + y * -1.5371385f + z * -0.4985314f;
        float g = x * -0.9692660f + y * 1.8760108f + z * 0.0415560f;
        float b = x * 0.0556434f + y * -0.2040259f + z * 1.0572252f;

        // Linear to sRGB
        float ToSrgb(float c)
        {
            if (c <= 0.0031308f) return 12.92f * c;
            return 1.055f * MathF.Pow(c, 1f / 2.4f) - 0.055f;
        }

        r = Math.Clamp(ToSrgb(r), 0, 1);
        g = Math.Clamp(ToSrgb(g), 0, 1);
        b = Math.Clamp(ToSrgb(b), 0, 1);

        return new ColorRGB(
            (byte)(r * 255),
            (byte)(g * 255),
            (byte)(b * 255));
    }

    public static float Distance(ColorLab a, ColorLab b)
    {
        float dl = a.L - b.L;
        float da = a.A - b.A;
        float db = a.B - b.B;
        return MathF.Sqrt(dl * dl + da * da + db * db);
    }
}