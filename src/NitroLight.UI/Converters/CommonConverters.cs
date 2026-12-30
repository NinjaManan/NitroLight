namespace NitroLight.UI.Converters;

using Microsoft.UI.Xaml.Data;
using System;
using NitroLight.UI.Models;

/// <summary>
/// Common value converters used throughout the application
/// </summary>
public class BoolToVisibilityConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value is bool b && b ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class InverseBoolToVisibilityConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value is bool b && !b ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class BoolToBrushConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is bool b && parameter is string param)
        {
            var parts = param.Split(',');
            if (parts.Length >= 2)
            {
                var trueBrush = Application.Current.Resources[parts[0]] as Brush;
                var falseBrush = Application.Current.Resources[parts[1]] as Brush;
                return b ? trueBrush : falseBrush;
            }
        }
        return Application.Current.Resources["NitroTextMutedBrush"];
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class BoolToStringConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is bool b && parameter is string param)
        {
            var parts = param.Split(';');
            if (parts.Length >= 2)
                return b ? parts[0] : parts[1];
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class FloatToPercentConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is float f)
            return $"{f:P0}";
        if (value is double d)
            return $"{d:P0}";
        return "0%";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class FloatToStringConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is float f && parameter is string format)
        {
            return string.Format(format, f);
        }
        if (value is float f2)
            return f2.ToString("F2");
        if (value is double d2)
            return d2.ToString("F2");
        return "0";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class DoubleToMsConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is double d)
            return $"{d:F1} ms";
        if (value is float f)
            return $"{f:F1} ms";
        return "0 ms";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ByteToPercentConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is byte b)
            return $"{(b / 255.0):P0}";
        return "0%";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ColorRGBToColorConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is ColorRGB rgb)
            return rgb.ToWindowsColor();
        return Colors.Black;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class BoolToYesNoConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value is bool b && b ? "Yes" : "No";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class KeyCountToStringConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is uint count)
            return $"{count} keys";
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class DateTimeToStringConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is DateTime dt)
        {
            if (dt == DateTime.MinValue) return "Never";
            return dt.ToString("HH:mm:ss");
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class AlgorithmToVisibilityConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is ColorAlgorithm algo && parameter is string param)
        {
            return algo.ToString() == param ? Visibility.Visible : Visibility.Collapsed;
        }
        return Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ProfileIdToActiveConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is string profileId && parameter is string activeId)
        {
            return profileId == activeId ? "● ACTIVE" : "";
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ProfileIdToDeletableConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is string profileId)
        {
            return profileId != "default" ? Visibility.Visible : Visibility.Collapsed;
        }
        return Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ZoneCountToStringConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is uint count)
        {
            return count == 1 ? "Single Zone" : $"{count} Zones";
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

/// <summary>
/// Converts SystemInfo to diagnostics text
/// </summary>
public class SystemInfoToDiagnosticsConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is SystemInfo info)
        {
            var lines = new System.Collections.Generic.List<string>();

            if (!string.IsNullOrEmpty(info.LaptopModel))
                lines.Add($"Laptop: {info.LaptopModel}");
            if (!string.IsNullOrEmpty(info.CpuName))
                lines.Add($"CPU: {info.CpuName}");
            if (!string.IsNullOrEmpty(info.GpuName))
                lines.Add($"GPU: {info.GpuName}");
            if (!string.IsNullOrEmpty(info.MemoryInfo))
                lines.Add($"Memory: {info.MemoryInfo}");
            if (!string.IsNullOrEmpty(info.OsVersion))
                lines.Add($"OS: {info.OsVersion}");
            if (!string.IsNullOrEmpty(info.BiosVersion))
                lines.Add($"BIOS: {info.BiosVersion}");

            return string.Join("\n", lines);
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class NullToVisibilityConverter : IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value != null ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}