using System;
using System.Linq;
using System.Text;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Rendering;

public static class AsciiSpectrumRenderer
{
    public static string RenderSpectrum(SpectrumFrameViewModel? spectrum, int width = 72, int height = 12)
    {
        if (spectrum is null || spectrum.PowerDb.Count == 0) return "<no spectrum>";

        var bins = spectrum.PowerDb.ToArray();
        var min = bins.Min();
        var max = bins.Max();
        var span = Math.Max(1e-6f, max - min);
        var columns = new float[Math.Min(width, bins.Length)];
        for (var x = 0; x < columns.Length; ++x)
        {
            var src = (int)Math.Round((double)x / Math.Max(1, columns.Length - 1) * (bins.Length - 1));
            columns[x] = (bins[src] - min) / span;
        }

        var sb = new StringBuilder();
        for (var row = height - 1; row >= 0; --row)
        {
            var threshold = (float)row / Math.Max(1, height - 1);
            for (var x = 0; x < columns.Length; ++x)
            {
                sb.Append(columns[x] >= threshold ? '█' : ' ');
            }
            sb.AppendLine();
        }
        sb.AppendLine($"Peak bin: {spectrum.PeakBin}, mean floor: {spectrum.MeanNoiseFloorDb:F1} dB");
        return sb.ToString();
    }

    public static string RenderWaterfall(LiveSessionViewModel session, int maxRows = 8, int maxColumns = 72)
    {
        if (session.WaterfallRows.Count == 0) return "<no waterfall>";
        const string shades = " .:-=+*#%@";
        var sb = new StringBuilder();
        var rows = session.WaterfallRows.TakeLast(Math.Min(maxRows, session.WaterfallRows.Count)).ToArray();
        foreach (var row in rows)
        {
            if (row.PowerDb.Count == 0) continue;
            var bins = row.PowerDb.ToArray();
            var min = bins.Min();
            var max = bins.Max();
            var span = Math.Max(1e-6f, max - min);
            var width = Math.Min(maxColumns, bins.Length);
            for (var x = 0; x < width; ++x)
            {
                var src = (int)Math.Round((double)x / Math.Max(1, width - 1) * (bins.Length - 1));
                var normalized = (bins[src] - min) / span;
                var shadeIndex = Math.Clamp((int)Math.Round(normalized * (shades.Length - 1)), 0, shades.Length - 1);
                sb.Append(shades[shadeIndex]);
            }
            sb.AppendLine();
        }
        return sb.ToString();
    }
}
