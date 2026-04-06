using System;
using System.IO;
using System.Text;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class ReportExportService
{
    public string BuildMarkdown(ReportDashboardViewModel dashboard, LiveSessionViewModel liveSession)
    {
        ArgumentNullException.ThrowIfNull(dashboard);
        ArgumentNullException.ThrowIfNull(liveSession);

        var sb = new StringBuilder();
        sb.AppendLine("# SDR Operator Dashboard Report");
        sb.AppendLine();
        sb.AppendLine("## Session Summary");
        sb.AppendLine($"- Device: {liveSession.DeviceId}");
        sb.AppendLine($"- Center Frequency: {liveSession.CenterFrequencyHz:F0} Hz");
        sb.AppendLine($"- Sample Rate: {liveSession.SampleRateSps:F0} sps");
        sb.AppendLine($"- Packets: {liveSession.Snapshot?.PacketCount ?? 0}");
        sb.AppendLine();
        sb.AppendLine("## Dashboard Sessions");
        sb.AppendLine("| Session | Device | Events | Occupancy | Span |");
        sb.AppendLine("|---|---|---:|---:|---|");
        foreach (var row in dashboard.Sessions)
            sb.AppendLine($"| {row.SessionId} | {row.DeviceId} | {row.EventCount} | {row.OccupancyBins} | {row.FrequencySpanText} |");
        sb.AppendLine();
        sb.AppendLine("## Detector Trends");
        sb.AppendLine("| Detector | Event Count | Mean Frequency | Mean SNR |");
        sb.AppendLine("|---|---:|---:|---:|");
        foreach (var row in dashboard.DetectorTrends)
            sb.AppendLine($"| {row.DetectorId} | {row.EventCount} | {row.MeanFrequencyText} | {row.MeanSnrText} |");
        sb.AppendLine();
        sb.AppendLine("## Session Timeline");
        sb.AppendLine("| Frame | Detector | Frequency (Hz) | Power (dB) | Confidence |");
        sb.AppendLine("|---:|---|---:|---:|---:|");
        foreach (var row in dashboard.SessionTimeline)
            sb.AppendLine($"| {row.FrameIndex} | {row.DetectorId} | {row.FrequencyHz:F0} | {row.PowerDb:F1} | {row.Confidence:F2} |");
        sb.AppendLine();
        sb.AppendLine("## Operator Annotations");
        sb.AppendLine("| Frame | Label | Note | Frequency (Hz) | Power (dB) |");
        sb.AppendLine("|---:|---|---|---:|---:|");
        foreach (var row in liveSession.Annotations)
            sb.AppendLine($"| {row.FrameIndex} | {row.Label} | {row.Note} | {row.FrequencyHz:F0} | {row.PowerDb:F1} |");
        return sb.ToString();
    }

    public void SaveMarkdown(string path, string markdown)
    {
        ArgumentNullException.ThrowIfNull(path);
        ArgumentNullException.ThrowIfNull(markdown);
        File.WriteAllText(path, markdown, Encoding.UTF8);
    }
}
